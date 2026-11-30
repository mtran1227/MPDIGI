#include <Arduino.h>

#include "esp_camera.h"
#include "SD_MMC.h"
#include "FS.h"

#include <WiFi.h>
#include <WebServer.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_TLV320DAC3100.h>

#include "driver/i2s.h"

#include "AudioGeneratorMP3.h"
#include "AudioFileSourceFS.h"
#include "AudioOutput.h"

#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"


// ============================================================
// I2C
// ============================================================

#define OLED_SDA 13
#define OLED_SCL 3

#define OLED_ADDRESS      0x3C
#define PRO_MINI_ADDRESS  0x21
#define DAC_ADDRESS       0x18


// ============================================================
// PRO MINI EVENTS
// ============================================================

#define SHUTTER_EVENT   0x01
#define MODE_EVENT      0x02
#define ENCODER_LEFT    0x04
#define ENCODER_RIGHT   0x08
#define SELECT_EVENT    0x10
#define TRANSFER_EVENT  0x20

volatile uint8_t audioControlEvents = 0;


// ============================================================
// AUDIO I2S
//
// Camera uses I2S0.
// Audio uses I2S1.
// ============================================================

#define AUDIO_I2S_PORT I2S_NUM_1

#define I2S_BCLK 4
#define I2S_WSEL 12
#define I2S_DATA 1


// ============================================================
// CAMERA PINS
// ============================================================

#define PWDN_GPIO_NUM   32
#define RESET_GPIO_NUM  -1

#define XCLK_GPIO_NUM    0
#define SIOD_GPIO_NUM   26
#define SIOC_GPIO_NUM   27

#define Y9_GPIO_NUM     35
#define Y8_GPIO_NUM     34
#define Y7_GPIO_NUM     39
#define Y6_GPIO_NUM     36
#define Y5_GPIO_NUM     21
#define Y4_GPIO_NUM     19
#define Y3_GPIO_NUM     18
#define Y2_GPIO_NUM      5

#define VSYNC_GPIO_NUM  25
#define HREF_GPIO_NUM   23
#define PCLK_GPIO_NUM   22


// ============================================================
// OLED
// ============================================================

Adafruit_SSD1306 display(
  128,
  64,
  &Wire,
  -1
);


// ============================================================
// DAC
// ============================================================

Adafruit_TLV320DAC3100 codec;


// ============================================================
// WEB SERVER
// ============================================================

WebServer server(80);

const char *wifiName = "DigiCam";
const char *wifiPassword = "digicam123";

bool transferServerRunning = false;


// ============================================================
// MODES
// ============================================================

enum DigiCamMode
{
  MODE_CAMERA,
  MODE_MUSIC,
  MODE_TRANSFER
};

DigiCamMode currentMode = MODE_CAMERA;


// ============================================================
// CAMERA STATE
// ============================================================

bool cameraRunning = false;
bool sdOK = false;

int picCounter = 1;


// ============================================================
// MUSIC STATE
// ============================================================

AudioGeneratorMP3 *mp3 = nullptr;
AudioFileSourceFS *audioFile = nullptr;

bool musicPlaying = false;
bool musicPaused = false;

bool transferPausedMusic = false;

int musicVolume = 50;

int selectedSong = 0;
int playingSong = -1;


// ============================================================
// SONG DATABASE
// ============================================================

#define MAX_SONGS 100

struct Song
{
  String filename;
  String title;
};

Song songs[MAX_SONGS];

int songCount = 0;


// ============================================================
// BAYER DITHER
// ============================================================

const uint8_t bayer[4][4] =
{
  { 0,  8,  2, 10 },
  {12,  4, 14,  6 },
  { 3, 11,  1,  9 },
  {15,  7, 13,  5 }
};


// ============================================================
// OLED MESSAGE
// ============================================================

void showMessage(
  const char *line1,
  const char *line2 = "",
  const char *line3 = ""
)
{
  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 10);
  display.println(line1);

  display.setCursor(0, 27);
  display.println(line2);

  display.setCursor(0, 44);
  display.println(line3);

  display.display();
}


// ============================================================
// I2C DEVICE CHECK
// ============================================================

bool i2cDevicePresent(uint8_t address)
{
  Wire.beginTransmission(address);

  return Wire.endTransmission() == 0;
}


// ============================================================
// READ CONTROLS
// ============================================================

uint8_t readControls()
{
  Wire.requestFrom(PRO_MINI_ADDRESS, 1);

  if (Wire.available())
  {
    return Wire.read();
  }

  return 0;
}


// ============================================================
// POLL CONTROLS WHILE MP3 IS DECODING
// ============================================================

void pollControlsDuringAudio()
{
  Wire.requestFrom(PRO_MINI_ADDRESS, 1);

  if (Wire.available())
  {
    uint8_t e = Wire.read();

    if (e)
    {
      audioControlEvents |= e;
    }
  }
}


// ============================================================
// CUSTOM AUDIO OUTPUT
// ============================================================

class AudioOutputDigiCam : public AudioOutput
{
public:

  AudioOutputDigiCam()
  {
    hertz = 44100;
    bps = 16;
    channels = 2;

    gainF2P6 = 64;

    started = false;
    volume = 50;
  }


  void setVolume(int newVolume)
  {
    if (newVolume < 0)
      newVolume = 0;

    if (newVolume > 100)
      newVolume = 100;

    volume = newVolume;
  }


  bool begin() override
  {
    if (started)
      return true;


    i2s_config_t config = {};


    config.mode =
      (i2s_mode_t)(
        I2S_MODE_MASTER |
        I2S_MODE_TX
      );


    config.sample_rate = hertz;

    config.bits_per_sample =
      I2S_BITS_PER_SAMPLE_16BIT;

    config.channel_format =
      I2S_CHANNEL_FMT_RIGHT_LEFT;

    config.communication_format =
      I2S_COMM_FORMAT_STAND_I2S;

    config.intr_alloc_flags = 0;


    // ========================================================
    // LARGER AUDIO DMA BUFFER
    //
    // Old:
    //   8 x 128
    //
    // New:
    //   8 x 512
    //
    // Gives the camera/OLED much more time before audio
    // underruns.
    // ========================================================

    config.dma_buf_count = 8;
    config.dma_buf_len = 512;


    config.use_apll = false;
    config.tx_desc_auto_clear = true;
    config.fixed_mclk = 0;


    esp_err_t result =
      i2s_driver_install(
        AUDIO_I2S_PORT,
        &config,
        0,
        NULL
      );


    if (result != ESP_OK)
      return false;


    i2s_pin_config_t pins = {};

    pins.bck_io_num = I2S_BCLK;
    pins.ws_io_num = I2S_WSEL;
    pins.data_out_num = I2S_DATA;
    pins.data_in_num = I2S_PIN_NO_CHANGE;


    result =
      i2s_set_pin(
        AUDIO_I2S_PORT,
        &pins
      );


    if (result != ESP_OK)
    {
      i2s_driver_uninstall(
        AUDIO_I2S_PORT
      );

      return false;
    }


    result =
      i2s_set_clk(
        AUDIO_I2S_PORT,
        hertz,
        I2S_BITS_PER_SAMPLE_16BIT,
        I2S_CHANNEL_STEREO
      );


    if (result != ESP_OK)
    {
      i2s_driver_uninstall(
        AUDIO_I2S_PORT
      );

      return false;
    }


    started = true;

    return true;
  }


  bool SetRate(int hz) override
  {
    hertz = hz;


    if (started)
    {
      return (
        i2s_set_clk(
          AUDIO_I2S_PORT,
          hertz,
          I2S_BITS_PER_SAMPLE_16BIT,
          I2S_CHANNEL_STEREO
        ) == ESP_OK
      );
    }


    return true;
  }


  bool SetBitsPerSample(int bits) override
  {
    bps = bits;

    return bits == 16;
  }


  bool SetChannels(int chan) override
  {
    channels = chan;

    return (
      chan == 1 ||
      chan == 2
    );
  }


  bool ConsumeSample(int16_t sample[2]) override
  {
    if (!started)
      return false;


    static uint16_t controlCounter = 0;
    static uint16_t yieldCounter = 0;


    controlCounter++;
    yieldCounter++;


    // ========================================================
    // CHECK CONTROLS
    // ========================================================

    if (controlCounter >= 128)
    {
      controlCounter = 0;


      pollControlsDuringAudio();


      if (audioControlEvents != 0)
      {
        return false;
      }
    }


    // ========================================================
    // PERIODICALLY RETURN TO MAIN LOOP
    //
    // Old value was 1024.
    //
    // 4096 gives MP3 much more uninterrupted time to feed
    // the larger I2S buffer.
    // ========================================================

    if (yieldCounter >= 4096)
    {
      yieldCounter = 0;

      return false;
    }


    // ========================================================
    // AUDIO SAMPLE
    // ========================================================

    int32_t left;
    int32_t right;


    if (channels == 1)
    {
      left = sample[0];
      right = sample[0];
    }
    else
    {
      left = sample[0];
      right = sample[1];
    }


    // Software volume

    left =
      (left * volume) / 100;

    right =
      (right * volume) / 100;


    int16_t output[2];

    output[0] =
      (int16_t)left;

    output[1] =
      (int16_t)right;


    size_t written = 0;


    esp_err_t result =
      i2s_write(
        AUDIO_I2S_PORT,
        output,
        sizeof(output),
        &written,
        portMAX_DELAY
      );


    return (
      result == ESP_OK &&
      written == sizeof(output)
    );
  }


  bool stop() override
  {
    if (started)
    {
      i2s_zero_dma_buffer(
        AUDIO_I2S_PORT
      );


      i2s_driver_uninstall(
        AUDIO_I2S_PORT
      );


      started = false;
    }


    return true;
  }


  bool loop() override
  {
    return true;
  }


private:

  bool started;
  int volume;
};


AudioOutputDigiCam *audioOut = nullptr;


// ============================================================
// CAMERA INIT
// ============================================================

bool initCamera(
  pixformat_t format,
  framesize_t frameSize
)
{
  if (cameraRunning)
    return true;


  camera_config_t config = {};


  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;


  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;


  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;


  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;


  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;


  config.xclk_freq_hz = 20000000;


  config.pixel_format = format;
  config.frame_size = frameSize;

  config.jpeg_quality = 10;

  config.fb_count = 1;

  config.fb_location =
    CAMERA_FB_IN_PSRAM;

  config.grab_mode =
    CAMERA_GRAB_LATEST;


  esp_err_t result =
    esp_camera_init(&config);


  if (result == ESP_OK)
  {
    cameraRunning = true;

    return true;
  }


  cameraRunning = false;

  return false;
}


// ============================================================
// START PREVIEW
// ============================================================

bool startPreviewMode()
{
  if (cameraRunning)
    return true;


  return initCamera(
    PIXFORMAT_GRAYSCALE,
    FRAMESIZE_QQVGA
  );
}


// ============================================================
// STOP CAMERA
// ============================================================

void stopCamera()
{
  if (!cameraRunning)
    return;


  esp_camera_deinit();

  cameraRunning = false;

  delay(75);
}


// ============================================================
// DRAW CAMERA PREVIEW
// ============================================================

void drawPreview()
{
  if (!cameraRunning)
    return;


  camera_fb_t *fb =
    esp_camera_fb_get();


  if (!fb)
    return;


  display.clearDisplay();


  // ==========================================================
  // KEEP ORIGINAL PREVIEW METHOD
  // ==========================================================

  for (int y = 0; y < 64; y++)
  {
    int sx =
      50 +
      (y * 15) / 16;


    for (int x = 0; x < 128; x++)
    {
      int sy =
        (x * 15) / 16;


      uint8_t g =
        fb->buf[
          sy * fb->width +
          sx
        ];


      uint8_t threshold =
        bayer[y & 3][x & 3] *
        16 +
        8;


      if (g > threshold)
      {
        display.drawPixel(
          x,
          y,
          SSD1306_WHITE
        );
      }
    }
  }


  esp_camera_fb_return(fb);

  display.display();
}


// ============================================================
// DAC INIT
// ============================================================

bool initDAC()
{
  if (
    !codec.begin(
      DAC_ADDRESS,
      &Wire
    )
  )
  {
    return false;
  }


  codec.reset();

  delay(20);


  codec.setCodecInterface(
    TLV320DAC3100_FORMAT_I2S,
    TLV320DAC3100_DATA_LEN_16
  );


  codec.setCodecClockInput(
    TLV320DAC3100_CODEC_CLKIN_PLL
  );


  codec.setPLLClockInput(
    TLV320DAC3100_PLL_CLKIN_BCLK
  );


  codec.setPLLValues(
    1,
    1,
    8,
    0
  );


  codec.setNDAC(
    true,
    8
  );


  codec.setMDAC(
    true,
    2
  );


  codec.setDOSR(
    128
  );


  codec.powerPLL(
    true
  );


  codec.setDACDataPath(
    true,
    true,
    TLV320_DAC_PATH_NORMAL,
    TLV320_DAC_PATH_NORMAL,
    TLV320_VOLUME_STEP_1SAMPLE
  );


  codec.configureAnalogInputs(
    TLV320_DAC_ROUTE_MIXER,
    TLV320_DAC_ROUTE_MIXER,
    false,
    false
  );


  codec.setDACVolumeControl(
    false,
    false
  );


  codec.setChannelVolume(
    false,
    0
  );


  codec.setChannelVolume(
    true,
    0
  );


  codec.configureHeadphoneDriver(
    true,
    true
  );


  codec.configureHPL_PGA(
    0,
    true
  );


  codec.configureHPR_PGA(
    0,
    true
  );


  codec.setHPLVolume(
    true,
    6
  );


  codec.setHPRVolume(
    true,
    6
  );


  delay(100);

  return true;
}


// ============================================================
// LOAD SONG DATABASE
// ============================================================

void loadSongs()
{
  songCount = 0;


  if (!sdOK)
    return;


  File list =
    SD_MMC.open(
      "/music/songs.txt",
      FILE_READ
    );


  if (!list)
    return;


  while (
    list.available() &&
    songCount < MAX_SONGS
  )
  {
    String line =
      list.readStringUntil('\n');


    line.trim();


    if (line.length() == 0)
      continue;


    int separator =
      line.indexOf('|');


    if (separator < 0)
      continue;


    String filename =
      line.substring(
        0,
        separator
      );


    String title =
      line.substring(
        separator + 1
      );


    filename.trim();
    title.trim();


    String fullPath =
      "/music/" +
      filename;


    if (
      SD_MMC.exists(
        fullPath.c_str()
      )    )
    {
      songs[songCount].filename =
        fullPath;

      songs[songCount].title =
        title;

      songCount++;
    }
  }


  list.close();

  selectedSong = 0;
}


// ============================================================
// MUSIC SCREEN
// ============================================================

void drawMusicScreen()
{
  display.clearDisplay();

  display.setTextColor(
    SSD1306_WHITE
  );

  display.setTextSize(1);


  display.setCursor(0, 0);
  display.println("MUSIC");


  display.drawLine(
    0,
    10,
    127,
    10,
    SSD1306_WHITE
  );


  if (songCount == 0)
  {
    display.setCursor(0, 25);

    display.println(
      "No songs found"
    );

    display.display();

    return;
  }


  display.setCursor(0, 17);

  display.print(
    selectedSong + 1
  );

  display.print("/");

  display.println(
    songCount
  );


  display.setCursor(0, 31);


  String title =
    songs[selectedSong].title;


  if (title.length() > 20)
  {
    title =
      title.substring(
        0,
        20
      );
  }


  display.println(title);


  display.setCursor(0, 51);


  if (
    musicPlaying &&
    !musicPaused
  )
  {
    display.print(
      "PLAY VOL "
    );

    display.print(
      musicVolume
    );

    display.print("%");
  }
  else if (
    musicPlaying &&
    musicPaused
  )
  {
    display.print("PAUSED");
  }
  else
  {
    display.print("SELECT = PLAY");
  }


  display.display();
}


// ============================================================
// STOP MUSIC
// ============================================================

void stopMusic()
{
  if (mp3)
  {
    if (mp3->isRunning())
    {
      mp3->stop();
    }


    delete mp3;

    mp3 = nullptr;
  }


  if (audioFile)
  {
    delete audioFile;

    audioFile = nullptr;
  }


  if (audioOut)
  {
    audioOut->stop();

    delete audioOut;

    audioOut = nullptr;
  }


  musicPlaying = false;
  musicPaused = false;

  playingSong = -1;
}


// ============================================================
// PLAY SONG
// ============================================================

void playSong(int index)
{
  if (
    index < 0 ||
    index >= songCount
  )
  {
    return;
  }


  stopMusic();

  delay(30);


  String path =
    songs[index].filename;


  if (
    !SD_MMC.exists(
      path.c_str()
    )
  )
  {
    showMessage(
      "MP3 FAIL",
      "File missing"
    );

    delay(800);

    drawMusicScreen();

    return;
  }


  audioFile =
    new AudioFileSourceFS(
      SD_MMC,
      path.c_str()
    );


  audioOut =
    new AudioOutputDigiCam();


  audioOut->setVolume(
    musicVolume
  );


  mp3 =
    new AudioGeneratorMP3();


  if (
    !mp3->begin(
      audioFile,
      audioOut
    )
  )
  {
    showMessage(
      "MP3 FAIL",
      "Decoder begin"
    );


    delay(1000);


    stopMusic();

    drawMusicScreen();

    return;
  }


  selectedSong = index;
  playingSong = index;

  musicPlaying = true;
  musicPaused = false;


  if (
    currentMode ==
    MODE_MUSIC
  )
  {
    drawMusicScreen();
  }
}


// ============================================================
// VOLUME
// ============================================================

void volumeUp()
{
  musicVolume += 5;


  if (musicVolume > 100)
    musicVolume = 100;


  if (audioOut)
  {
    audioOut->setVolume(
      musicVolume
    );
  }


  drawMusicScreen();
}


void volumeDown()
{
  musicVolume -= 5;


  if (musicVolume < 0)
    musicVolume = 0;


  if (audioOut)
  {
    audioOut->setVolume(
      musicVolume
    );
  }


  drawMusicScreen();
}


// ============================================================
// SONG SELECTION
// ============================================================

void nextSong()
{
  if (songCount == 0)
    return;


  selectedSong++;


  if (
    selectedSong >=
    songCount
  )
  {
    selectedSong = 0;
  }


  drawMusicScreen();
}


void previousSong()
{
  if (songCount == 0)
    return;


  selectedSong--;


  if (
    selectedSong < 0
  )
  {
    selectedSong =
      songCount - 1;
  }


  drawMusicScreen();
}


// ============================================================
// SELECT / PLAY / PAUSE
// ============================================================

void handleSelect()
{
  if (songCount == 0)
    return;


  // Nothing playing
  if (!musicPlaying)
  {
    playSong(
      selectedSong
    );

    return;
  }


  // Playing -> pause
  if (!musicPaused)
  {
    musicPaused = true;


    if (audioOut)
    {
      i2s_zero_dma_buffer(
        AUDIO_I2S_PORT
      );
    }


    selectedSong =
      playingSong;


    drawMusicScreen();

    return;
  }


  // Same song -> resume
  if (
    selectedSong ==
    playingSong
  )
  {
    musicPaused = false;

    drawMusicScreen();

    return;
  }


  // Different song
  playSong(
    selectedSong
  );
}


// ============================================================
// SERVICE MUSIC
//
// Runs in CAMERA mode AND MUSIC mode.
// ============================================================

void serviceMusic()
{
  if (!musicPlaying)
    return;


  if (musicPaused)
    return;


  if (!mp3)
    return;


  if (
    audioControlEvents != 0
  )
  {
    return;
  }


  if (
    mp3->isRunning()
  )
  {
    mp3->loop();
  }


  if (
    audioControlEvents != 0
  )
  {
    return;
  }


  // Song naturally ended
  if (
    !mp3->isRunning()
  )
  {
    int next =
      playingSong + 1;


    if (
      next >=
      songCount
    )
    {
      next = 0;
    }


    selectedSong = next;

    playSong(next);
  }
}


// ============================================================
// PHOTO CAPTURE
// ============================================================

void capturePhoto()
{
  if (!sdOK)
  {
    showMessage(
      "PHOTO FAIL",
      "No SD"
    );

    delay(700);

    return;
  }


  showMessage(
    "Taking photo..."
  );


  // ==========================================================
  // PAUSE MUSIC TEMPORARILY
  // ==========================================================

  bool resumeMusic =
    (
      musicPlaying &&
      !musicPaused
    );


  if (resumeMusic)
  {
    musicPaused = true;


    if (audioOut)
    {
      i2s_zero_dma_buffer(
        AUDIO_I2S_PORT
      );
    }
  }


  // ==========================================================
  // SWITCH CAMERA TO JPEG
  // ==========================================================

  stopCamera();


  if (
    !initCamera(
      PIXFORMAT_JPEG,
      FRAMESIZE_UXGA
    )
  )
  {
    showMessage(
      "PHOTO FAIL",
      "JPEG camera"
    );


    delay(700);


    stopCamera();

    startPreviewMode();


    if (resumeMusic)
    {
      musicPaused = false;
    }


    return;
  }


  // Allow exposure to settle.

  for (
    int i = 0;
    i < 5;
    i++
  )
  {
    camera_fb_t *frame =
      esp_camera_fb_get();


    if (frame)
    {
      esp_camera_fb_return(
        frame
      );
    }


    delay(60);
  }


  camera_fb_t *fb =
    esp_camera_fb_get();


  if (!fb)
  {
    showMessage(
      "PHOTO FAIL",
      "No frame"
    );
  }
  else
  {
    char path[32];


    do
    {
      snprintf(
        path,
        sizeof(path),
        "/pic_%04d.jpg",
        picCounter++
      );
    }
    while (
      SD_MMC.exists(path)
    );


    File file =
      SD_MMC.open(
        path,
        FILE_WRITE
      );


    if (!file)
    {
      showMessage(
        "PHOTO FAIL",
        "SD write"
      );
    }
    else
    {
      size_t written =
        file.write(
          fb->buf,
          fb->len
        );


      file.close();


      if (
        written ==
        fb->len
      )
      {
        showMessage(
          "PHOTO SAVED",
          path + 1
        );
      }
      else
      {
        showMessage(
          "PHOTO FAIL",
          "Bad write"
        );
      }
    }


    esp_camera_fb_return(
      fb
    );
  }


  delay(300);


  // ==========================================================
  // RESTORE CAMERA PREVIEW
  // ==========================================================

  stopCamera();


  if (
    startPreviewMode()
  )
  {
    // Throw away first two frames.

    for (
      int i = 0;
      i < 2;
      i++
    )
    {
      camera_fb_t *frame =
        esp_camera_fb_get();


      if (frame)
      {
        esp_camera_fb_return(
          frame
        );
      }


      delay(30);
    }


    drawPreview();
  }
  else
  {
    showMessage(
      "CAMERA FAIL",
      "Preview restart"
    );
  }


  // ==========================================================
  // RESUME MUSIC
  // ==========================================================

  if (resumeMusic)
  {
    musicPaused = false;
  }
}


// ============================================================
// TRANSFER HOME PAGE
// ============================================================

void handleHome()
{
  String html;


  html.reserve(3000);


  html +=
    "<!DOCTYPE html>"
    "<html>"
    "<head>"
    "<meta name='viewport' "
    "content='width=device-width,initial-scale=1'>"
    "<title>DigiCam</title>"
    "</head>"
    "<body>"
    "<h2>DigiCam Photos</h2>";


  File root =
    SD_MMC.open("/");


  int count = 0;


  if (root)
  {
    File file =
      root.openNextFile();


    while (file)
    {
      if (!file.isDirectory())
      {
        String name =
          String(file.name());


        String lower = name;

        lower.toLowerCase();


        if (
          lower.endsWith(".jpg") ||
          lower.endsWith(".jpeg")
        )
        {
          count++;


          html += "<p>";

          html += name;

          html +=
            " - <a href='/download?file=";

          html += name;

          html +=
            "'>Download</a></p>";
        }
      }


      file.close();

      file =
        root.openNextFile();
    }


    root.close();
  }


  if (count == 0)
  {
    html +=
      "<p>No photos found.</p>";
  }


  html +=
    "</body></html>";


  server.send(
    200,
    "text/html",
    html
  );
}


// ============================================================
// DOWNLOAD PHOTO
// ============================================================

void handleDownload()
{
  if (
    !server.hasArg("file")
  )
  {
    server.send(
      400,
      "text/plain",
      "Missing file"
    );

    return;
  }


  String path =
    server.arg("file");


  path.replace(
    "..",
    ""
  );


  if (
    !path.startsWith("/")
  )
  {
    path =
      "/" +
      path;
  }


  String lower = path;

  lower.toLowerCase();


  if (
    !lower.endsWith(".jpg") &&
    !lower.endsWith(".jpeg")
  )
  {
    server.send(
      403,
      "text/plain",
      "Not JPEG"
    );

    return;
  }


  if (
    !SD_MMC.exists(
      path.c_str()
    )
  )
  {
    server.send(
      404,
      "text/plain",
      "Not found"
    );

    return;
  }


  File file =
    SD_MMC.open(
      path.c_str(),
      FILE_READ
    );


  if (!file)
  {
    server.send(
      500,
      "text/plain",
      "Open failed"
    );

    return;
  }


  server.sendHeader(
    "Content-Disposition",
    "attachment; filename=\"" +
    String(file.name()) +
    "\""
  );


  server.streamFile(
    file,
    "image/jpeg"
  );


  file.close();
}


// ============================================================
// ENTER CAMERA MODE
// ============================================================

void enterCameraMode()
{
  currentMode =
    MODE_CAMERA;


  // Camera should normally still be running when coming
  // directly from Music mode.

  if (!cameraRunning)
  {
    showMessage(
      "Starting camera..."
    );


    if (
      !startPreviewMode()
    )
    {      showMessage(
        "CAMERA FAIL",
        "Preview"
      );

      return;
    }


    // Let camera stabilize.

    for (
      int i = 0;
      i < 2;
      i++
    )
    {
      camera_fb_t *fb =
        esp_camera_fb_get();


      if (fb)
      {
        esp_camera_fb_return(
          fb
        );
      }


      delay(30);
    }
  }


  // Force immediate preview so we don't remain on
  // the Music screen.

  drawPreview();
}


// ============================================================
// ENTER MUSIC MODE
// ============================================================

void enterMusicMode()
{
  currentMode =
    MODE_MUSIC;


  if (
    playingSong >= 0 &&
    playingSong < songCount
  )
  {
    selectedSong =
      playingSong;
  }


  drawMusicScreen();
}


// ============================================================
// SHORT MODE PRESS
//
// CAMERA <-> MUSIC
// ============================================================

void handleShortMode()
{
  if (
    currentMode ==
    MODE_CAMERA
  )
  {
    enterMusicMode();

    return;
  }


  if (
    currentMode ==
    MODE_MUSIC
  )
  {
    enterCameraMode();

    return;
  }
}


// ============================================================
// START TRANSFER
// ============================================================

void startTransferMode()
{
  if (
    currentMode ==
    MODE_TRANSFER
  )
  {
    return;
  }


  currentMode =
    MODE_TRANSFER;


  transferPausedMusic =
    (
      musicPlaying &&
      !musicPaused
    );


  if (
    transferPausedMusic
  )
  {
    musicPaused = true;


    if (audioOut)
    {
      i2s_zero_dma_buffer(
        AUDIO_I2S_PORT
      );
    }
  }


  stopCamera();


  showMessage(
    "TRANSFER",
    "Starting WiFi..."
  );


  WiFi.mode(
    WIFI_AP
  );


  if (
    !WiFi.softAP(
      wifiName,
      wifiPassword
    )
  )
  {
    showMessage(
      "TRANSFER FAIL",
      "WiFi AP"
    );

    return;
  }


  server.on(
    "/",
    HTTP_GET,
    handleHome
  );


  server.on(
    "/download",
    HTTP_GET,
    handleDownload
  );


  server.begin();


  transferServerRunning =
    true;


  IPAddress ip =
    WiFi.softAPIP();


  display.clearDisplay();

  display.setTextSize(1);

  display.setTextColor(
    SSD1306_WHITE
  );


  display.setCursor(0, 0);

  display.println(
    "TRANSFER MODE"
  );


  display.setCursor(0, 16);

  display.print("WiFi: ");

  display.println(
    wifiName
  );


  display.setCursor(0, 29);

  display.println(
    "PW: digicam123"
  );


  display.setCursor(0, 43);

  display.print("Open: ");

  display.println(ip);


  display.display();
}


// ============================================================
// STOP TRANSFER
// ============================================================

void stopTransferMode()
{
  if (
    transferServerRunning
  )
  {
    server.stop();

    transferServerRunning =
      false;
  }


  WiFi.softAPdisconnect(
    true
  );


  WiFi.mode(
    WIFI_OFF
  );


  delay(200);


  currentMode =
    MODE_CAMERA;


  showMessage(
    "Starting camera..."
  );


  if (
    !startPreviewMode()
  )
  {
    showMessage(
      "CAMERA FAIL",
      "After transfer"
    );

    return;
  }


  // Let camera stabilize.

  for (
    int i = 0;
    i < 2;
    i++
  )
  {
    camera_fb_t *fb =
      esp_camera_fb_get();


    if (fb)
    {
      esp_camera_fb_return(
        fb
      );
    }


    delay(30);
  }


  // Force preview immediately.

  drawPreview();


  // Resume music if it was playing before transfer.

  if (
    transferPausedMusic
  )
  {
    musicPaused = false;

    transferPausedMusic =
      false;
  }
}


// ============================================================
// SETUP
// ============================================================

void setup()
{
  WRITE_PERI_REG(
    RTC_CNTL_BROWN_OUT_REG,
    0
  );


  WiFi.mode(
    WIFI_OFF
  );


  // ==========================================================
  // I2C
  // ==========================================================

  Wire.begin(
    OLED_SDA,
    OLED_SCL
  );


  // Keep shared I2C bus conservative for Pro Mini.

  Wire.setClock(
    100000
  );


  // ==========================================================
  // OLED
  // ==========================================================

  if (
    !display.begin(
      SSD1306_SWITCHCAPVCC,
      OLED_ADDRESS
    )
  )
  {
    while (true)
    {
      delay(1000);
    }
  }


  showMessage(
    "DIGICAM",
    "Starting..."
  );


  delay(300);


  // ==========================================================
  // PRO MINI CHECK
  // ==========================================================

  if (
    !i2cDevicePresent(
      PRO_MINI_ADDRESS
    )
  )
  {
    showMessage(
      "WARNING",
      "Pro Mini missing"
    );


    delay(1000);
  }


  // ==========================================================
  // DAC CHECK
  // ==========================================================

  if (
    !i2cDevicePresent(
      DAC_ADDRESS
    ) ||
    !initDAC()
  )
  {
    showMessage(
      "WARNING",
      "DAC missing"
    );


    delay(1000);
  }


  // ==========================================================
  // SD
  // ==========================================================

  sdOK =
    SD_MMC.begin(
      "/sdcard",
      true
    );


  if (!sdOK)
  {
    showMessage(
      "WARNING",
      "SD missing"
    );


    delay(1000);
  }
  else
  {
    loadSongs();
  }


  // ==========================================================
  // CAMERA
  // ==========================================================

  showMessage(
    "CAMERA",
    "Starting..."
  );


  if (
    !startPreviewMode()
  )
  {
    showMessage(
      "CAMERA FAIL"
    );


    while (true)
    {
      delay(1000);
    }
  }


  currentMode =
    MODE_CAMERA;


  // Throw away first two frames.

  for (
    int i = 0;
    i < 2;
    i++
  )
  {
    camera_fb_t *fb =
      esp_camera_fb_get();


    if (fb)
    {
      esp_camera_fb_return(
        fb
      );
    }


    delay(30);
  }


  drawPreview();
}


// ============================================================
// LOOP
// ============================================================

void loop()
{
  // ==========================================================
  // TRANSFER MODE
  // ==========================================================

  if (
    currentMode ==
    MODE_TRANSFER
  )
  {
    server.handleClient();


    uint8_t events =
      readControls();


    // Short MODE exits Transfer.

    if (
      events &
      MODE_EVENT
    )
    {
      stopTransferMode();

      delay(80);
    }


    return;
  }


  // ==========================================================
  // READ CONTROLS
  // ==========================================================

  uint8_t events =
    readControls();


  // Merge controls discovered while MP3 was decoding.

  if (
    audioControlEvents != 0
  )
  {
    events |=
      audioControlEvents;


    audioControlEvents =
      0;
  }


  // ==========================================================
  // LONG MODE
  //
  // Camera/Music -> Transfer
  // ==========================================================

  if (
    events &
    TRANSFER_EVENT
  )
  {
    startTransferMode();

    delay(80);

    return;
  }


  // ==========================================================
  // SHORT MODE
  //
  // Camera <-> Music
  // ==========================================================

  if (
    events &
    MODE_EVENT
  )
  {
    handleShortMode();

    delay(60);

    return;
  }


  // ==========================================================
  // CAMERA MODE
  // ==========================================================

  if (
    currentMode ==
    MODE_CAMERA
  )
  {
    // --------------------------------------------------------
    // SHUTTER
    // --------------------------------------------------------

    if (
      events &
      SHUTTER_EVENT
    )
    {
      capturePhoto();

      return;
    }


    // --------------------------------------------------------
    // KEEP MUSIC PLAYING IN BACKGROUND
    // --------------------------------------------------------

    serviceMusic();


    // A control was found while MP3 was running.
    // Return immediately so it gets processed next pass.

    if (
      audioControlEvents != 0
    )
    {
      return;
    }


    // --------------------------------------------------------
    // CAMERA PREVIEW
    //
    // No music:
    //      125 ms = about 8 FPS
    //
    // Music:
    //      300 ms = about 3.3 FPS
    //
    // This gives MP3/I2S priority while music is playing.
    // --------------------------------------------------------

    static unsigned long
      lastPreview = 0;


    unsigned long
      previewInterval;


    if (
      musicPlaying &&
      !musicPaused
    )
    {
      previewInterval =
        150;
    }
    else
    {
      previewInterval =
        125;
    }


    if (
      millis() -
      lastPreview >=
      previewInterval
    )
    {
      lastPreview =
        millis();


      drawPreview();
    }


    return;
  }


  // ==========================================================
  // MUSIC MODE
  // ==========================================================

  if (
    currentMode ==
    MODE_MUSIC
  )
  {
    // --------------------------------------------------------
    // SELECT
    // --------------------------------------------------------

    if (
      events &
      SELECT_EVENT
    )
    {
      handleSelect();

      delay(40);

      return;
    }


    // --------------------------------------------------------
    // ENCODER LEFT
    // --------------------------------------------------------

    if (
      events &
      ENCODER_LEFT
    )
    {
      if (
        musicPlaying &&
        !musicPaused
      )
      {
        volumeDown();
      }
      else
      {
        previousSong();
      }


      delay(15);

      return;
    }


    // --------------------------------------------------------
    // ENCODER RIGHT
    // --------------------------------------------------------

    if (
      events &
      ENCODER_RIGHT
    )
    {
      if (
        musicPlaying &&
        !musicPaused
      )
      {
        volumeUp();
      }
      else
      {
        nextSong();
      }


      delay(15);

      return;
    }


    // --------------------------------------------------------
    // KEEP MUSIC PLAYING
    // --------------------------------------------------------

    serviceMusic();
  }
}