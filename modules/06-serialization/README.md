<div dir="rtl">

# ماژول ۰۶: سریالسازی و دیسریالسازی پورتابل (`Host ↔ AVR ↔ STM32`)

## حادثه آزمایشگاه: چرا فریم ۹ بایتی AVR روی کامپیوتر قاطی میاد؟

فکر کنید یه گره سنسور روی **ATmega328P (AVR)** ساختید که هر ثانیه چهار تا داده رو جمع می‌کنه توی یه `struct` و می‌فرسته روی `UART` برای نرم‌افزار مانیتورینگ روی **ویندوز** یا برد مرکزی **STM32**:

<div dir="ltr">

```c
typedef struct {
    uint8_t nodeId;      /* 1 byte */
    uint16_t voltageMv;  /* 2 bytes */
    int16_t tempDeciC;   /* 2 bytes (دما با دقت دهم درجه، مثلاً -125 یعنی -12.5 C) */
    uint32_t uptimeSec;  /* 4 bytes */
} TelemetryFrame;
```

</div>

راحت‌ترین (و خطرناک‌ترین!) فکری که به ذهن آدم می‌رسه اینه که مستقیم خودِ بایت‌های `struct` رو از RAM بفرستیم روی سیم:

<div dir="ltr">

```c
/* سمت فرستنده (AVR): ارسال خام بایت‌های ساختار از RAM */
uartSendBytes((const uint8_t *)&frame, sizeof(frame));

/* سمت گیرنده (PC / STM32): دریافت و کپی مستقیم توی ساختار! */
TelemetryFrame rxFrame;
memcpy(&rxFrame, rxBuffer, sizeof(rxFrame));
```

</div>

به محض اینکه این کد رو بین AVR و PC تست می‌کنید، می‌بینید تمام عددها بی‌ربط و خراب چاپ میشن! خب چرا؟ چون اینجا **سه تا دشمن خاموش** هم‌زمان دست به یکی کردن:

1. **اختلاف Padding و سایز (`9` بایت در برابر `12` بایت):**
   روی AVR تراز ۱ بایتیه؛ پس `sizeof(TelemetryFrame) == 9` هست و `9` بایت میره روی سیم. اما روی ویندوز و STM32 به‌خاطر تراز حافظه (ماژول ۰۴)، بین `nodeId` و `voltageMv` **۱ بایت Padding** و بین `tempDeciC` و `uptimeSec` **۲ بایت Padding** جا می‌گیره؛ یعنی `sizeof(TelemetryFrame) == 12`! گیرنده یا منتظر ۱۲ بایت می‌مونه یا بایت‌های داده رو می‌ریزه توی حفره‌های Padding!
2. **اختلاف ترتیب بایت‌ها (`Endianness`):**
   یه عدد ۱۶ یا ۳۲ بیتی چند بایت داره، اما کدوم بایتش توی آدرس اول می‌شینه؟
   - **Little-Endian** (x86، AVR و حالت پیش‌فرض STM32): بایت کم‌ارزش (`LSB`) اول میاد (`0x1234` توی حافظه میشه `34 12`).
   - **Big-Endian** (خیلی از پروتکل‌های شبکه، Modbus، CANopen و Network Byte Order): بایت پرارزش (`MSB`) اول قرار می‌گیره (`0x1234` میشه `12 34`).
3. **خطر `Unaligned Access` / `Strict Aliasing`:** اگه بافر `uint8_t *` رو مستقیم کست کنید به `(TelemetryFrame *)`، روی ARM Cortex-M می‌تونه بلافاصله **`HardFault`** بزنه!

---

## ۱. دو تا مسیر داریم: `Overlay` (`union`) در برابر `Byte-Shift` پورتابل

### الف) روش `union Overlay` (فقط برای تست حافظه، نه برای سیم ارتباطی!)
توی زبان C یه **`union`** (برخلاف `struct` که فیلدها رو پشت سر هم می‌چینه) همه فیلدهاش رو **دقیقاً روی یه آدرس مشترک** می‌ندازه؛ و سایز `union` میشه اندازه بزرگ‌ترین عضوش (با تراز):

<div dir="ltr">

```c
typedef union {
    uint16_t fullValue;
    uint8_t rawBytes[2];
} Overlay16;
```

</div>

<div dir="ltr">

```text
Overlay16 in RAM (2 bytes shared):
+------------------+------------------+
|    rawBytes[0]   |    rawBytes[1]   |
+------------------+------------------+
|<---------- fullValue (16b) -------->|

If fullValue = 0x1234:
  On Little-Endian (PC/AVR/STM32): rawBytes[0] = 0x34, rawBytes[1] = 0x12
  On Big-Endian (Network / PowerPC): rawBytes[0] = 0x12, rawBytes[1] = 0x34
```

</div>

همون‌طور که می‌بینید، `Overlay16` برای **فهمیدن Endianness خود پردازنده** جالبه، اما چون مستقیماً به چیدمان بایت‌های همون CPU و Padding گره خورده، **اصلاً نباید ازش برای فرستادن فریم روی سیم استفاده کنید**.

### ب) روش مهندسی و ۱۰۰٪ پورتابل: `Byte-Shift` و `Bitmask`
به‌جای کپی حافظه خام `struct`، قرارداد پروتکل رو سفت و صریح می‌بندیم: **«روی سیم همیشه دقیقاً ۹ بایت به ترتیب Big-Endian رد و بدل میشه، اصلاً مهم نیست CPU چی باشه!»**

<div dir="ltr">

```text
TelemetryFrame (PC/STM32 RAM: 12B | AVR RAM: 9B)
   |
   | serializeTelemetryBe() [Big-Endian Bitwise Shift]
   v
Wire Frame (ALWAYS 9 bytes on every CPU):
[0]: nodeId               (1B)
[1]: voltageMv >> 8       (MSB)
[2]: voltageMv & 0xFF     (LSB)
[3]: tempDeciC >> 8       (MSB, cast via uint16_t!)
[4]: tempDeciC & 0xFF     (LSB)
[5]: uptimeSec >> 24      (MSB)
[6]: (uptimeSec >> 16) & 0xFF
[7]: (uptimeSec >> 8)  & 0xFF
[8]: uptimeSec & 0xFF     (LSB)
```

</div>

---

## ۲. جراحی خط‌به‌خط `serializeTelemetryBe` و `deserializeTelemetryBe`

بیاید کد واقعی [telemetry_codec.c](./examples/telemetry_codec.c) رو خط‌به‌خط ببینیم که هر کستش دقیقاً جلوی چه فاجعه‌ای رو می‌گیره:

<div dir="ltr">

```c
bool serializeTelemetryBe(const TelemetryFrame *frame, uint8_t *outBuf, size_t bufCapacity) {
    if (frame == NULL || outBuf == NULL || bufCapacity < TELEMETRY_WIRE_SIZE) {
        return false;
    }

    /* تبدیل عدد منفی علامت‌دار به uint16_t قبل از شیفت راست (جلوگیری از UB!) */
    uint16_t tempBits = (uint16_t)frame->tempDeciC;

    outBuf[0] = frame->nodeId;
    outBuf[1] = (uint8_t)((frame->voltageMv >> 8) & 0xFFU);
    outBuf[2] = (uint8_t)(frame->voltageMv & 0xFFU);
    outBuf[3] = (uint8_t)((tempBits >> 8) & 0xFFU);
    outBuf[4] = (uint8_t)(tempBits & 0xFFU);
    outBuf[5] = (uint8_t)((frame->uptimeSec >> 24) & 0xFFUL);
    outBuf[6] = (uint8_t)((frame->uptimeSec >> 16) & 0xFFUL);
    outBuf[7] = (uint8_t)((frame->uptimeSec >> 8) & 0xFFUL);
    outBuf[8] = (uint8_t)(frame->uptimeSec & 0xFFUL);

    return true;
}
```

</div>

و حالا مسیر برعکس (**Deserialization**)، وقتی بایت‌ها از روی سیم می‌رسن و دوباره تبدیل میشن به `TelemetryFrame`:

<div dir="ltr">

```c
bool deserializeTelemetryBe(const uint8_t *inBuf, size_t bufLen, TelemetryFrame *outFrame) {
    if (inBuf == NULL || outFrame == NULL || bufLen < TELEMETRY_WIRE_SIZE) {
        return false;
    }

    uint16_t tempBits = (uint16_t)(((uint16_t)inBuf[3] << 8) | (uint16_t)inBuf[4]);

    outFrame->nodeId = inBuf[0];
    outFrame->voltageMv = (uint16_t)(((uint16_t)inBuf[1] << 8) | (uint16_t)inBuf[2]);
    outFrame->tempDeciC = (int16_t)tempBits;
    outFrame->uptimeSec = ((uint32_t)inBuf[5] << 24) |
                          ((uint32_t)inBuf[6] << 16) |
                          ((uint32_t)inBuf[7] << 8) |
                          (uint32_t)inBuf[8];

    return true;
}
```

</div>

### دو تا نکته مرگبار که همین چند خط نجاتشون میده:
1. **چرا `tempDeciC = -125` اول رفت توی `uint16_t`؟**
   عدد `-125` توی ۱۶ بیتِ Two's Complement میشه `0xFF83`. اگه مستقیم بنویسید `frame->tempDeciC >> 8`، شیفت راست روی عدد منفی توی استاندارد C غیرپورتابل (`Implementation-Defined`) هست! کست به `(uint16_t)` الگوی بیتی `0xFF83U` رو بی‌علامت و امن نگه می‌داره؛ پس بایت‌ها دقیقاً `FF` و `83` میشن و سمت گیرنده با `(int16_t)0xFF83U` دوباره دقیقاً `-125` برمی‌گرده!
2. **چرا `((uint32_t)inBuf[5] << 24)` انقدر حیاتیه؟**
   روی AVR نوع `int` شانزده بیتیه! اگه بنویسید `inBuf[5] << 24`، کامپایلر AVR اول `inBuf[5]` رو ارتقا میده به `int` **۱۶ بیتی** و بعد می‌خواد ۲۴ بیت شیفتش بده ← کل عدد میره رو هوا و صفر میشه! کست به `(uint32_t)` قبل از شیفت، عرض ۳۲ بیتی رو روی AVR هم تضمین می‌کنه.

> [!NOTE]
> **نکته معماری ARM Cortex-M / STM32:** پردازنده‌های ARM Cortex-M به‌طور پیش‌فرض Little-Endian هستن و حتی یه دستور سخت‌افزاری مخصوص به اسم **`REV`** (توی CMSIS تابع `__REV(val)`) برای برعکس‌کردن سریع ترتیب ۴ بایت توی یک سیکل دارن. ولی وقتی کد سریالسازیتون رو با همین الگوی استاندارد Byte-Shift بنویسید، بدون هیچ وابستگی به دستورهای خاص پردازنده هم روی AVR، هم روی STM32 و هم روی کامپیوتر دقیقاً همون ۹ بایت رو میده و از `HardFault` هم در امانید!

#### مقایسه زنده سایز `TelemetryFrame` و اسمبلی `serializeBe` روی Godbolt (`x86-64` در برابر `AVR`)
توی لینک زیر به چشم خودتون ببینید که `sizeof(TelemetryFrame)` روی x86-64 برمی‌گردونه `12` ولی روی AVR برمی‌گردونه `9`، در حالی که `serializeBe` توی هر دو دقیقاً بایت‌های یکسان می‌چینه:
- [مقایسه زنده Padding و Serialization در Godbolt (x86-64 gcc vs AVR gcc)](https://godbolt.org/clientstate/eyJzZXNzaW9ucyI6W3siaWQiOjEsImxhbmd1YWdlIjoiYyIsInNvdXJjZSI6IiNpbmNsdWRlIDxzdGRpbnQuaD5cblxudHlwZWRlZiBzdHJ1Y3Qge1xuICAgIHVpbnQ4X3Qgbm9kZUlkO1xuICAgIHVpbnQxNl90IHZvbHRhZ2VNdjsNCiAgICBpbnQxNl90IHRlbXBEZWNpQzsNCiAgICB1aW50MzJfdCB1cHRpbWVTZWM7XG59IFRlbGVtZXRyeUZyYW1lO1xuXG51aW50MzJfdCBnZXRGcmFtZVNpemUodm9pZCkge1xuICAgIHJldHVybiAodWludDMyX3Qpc2l6ZW9mKFRlbGVtZXRyeUZyYW1lKTsgLyogMTIgb24geDg2LTY0LCA5IG9uIEFWUiEgKi9cbn1cblxudm9pZCBzZXJpYWxpemVCZShjb25zdCBUZWxlbWV0cnlGcmFtZSAqZiwgdWludDhfdCAqb3V0KSB7XG4gICAgdWludDE2X3QgdCA9ICh1aW50MTZfdClmLT50ZW1wRGVjaUM7XG4gICAgb3V0WzBdID0gZi0+bm9kZUlkO1xuICAgIG91dFsxXSA9ICh1aW50OF90KShmLT52b2x0YWdlTXYgPj4gOCk7XG4gICAgb3V0WzJdID0gKHVpbnQ4X3QpKGYtPnZvbHRhZ2VNdiAmIDB4RkZVKTtcbiAgICBvdXRbM10gPSAodWludDhfdCkodCA+PiA4KTtcbiAgICBvdXRbNF0gPSAodWludDhfdCkodCAmIDB4RkZVKTtcbn1cbiIsImNvbXBpbGVycyI6W3siaWQiOiJjZzE0MiIsIm9wdGlvbnMiOiItc3RkPWMxMSAtTzIgLVdhbGwgLVdleHRyYSJ9LHsiaWQiOiJjYXZyZzE0MjAiLCJvcHRpb25zIjoiLW1tY3U9YXRtZWdhMzI4cCAtc3RkPWMxMSAtT3MgLVdhbGwgLVdleHRyYSJ9XX1dfQ)

خروجی واقعی دمو روی Host ([m06_serialization_demo.c](./examples/m06_serialization_demo.c)):

<!-- OUTPUT_START:m06_serialization_demo -->
<div dir="ltr">

```text
Host sizeof(TelemetryFrame) = 12 bytes (includes padding!)
Portable wire frame size    = 9 bytes
Wire bytes (Big-Endian)     : 2A 13 79 FF 83 01 02 03 04
Decoded: node=0x2A, v=4985 mV, temp=-125 dC, up=0x01020304
Host Overlay16 bytes for 0x1234: [34, 12] (Little-Endian)
```

</div>
<!-- OUTPUT_END:m06_serialization_demo -->

و دقیقاً همون کد `telemetry_codec.c` وقتی روی `ATmega328P` کامپایل میشه ([avr/avr_main.c](./avr/avr_main.c)) دقیقاً همون ۹ بایت `2A 13 79 FF 83 01 02 03 04` رو تولید می‌کنه:

<!-- OUTPUT_START:avr_m06_serialization -->
<div dir="ltr">

```text
AVR sizeof(TelemetryFrame)=9, WireSize=9
AVR Wire: 2A 13 79 FF 83 01 02 03 04
AVR Decoded: node=0x2A v=4985 t=-125
```

</div>
<!-- OUTPUT_END:avr_m06_serialization -->

---

## ۳. سریالسازی `float` و `Tagged union` (پیش‌نیاز ماژول ۱۲)

حالا اگه بخواید یه عدد اعشاری `float` (۴ بایتی IEEE-754) رو بدون Pointer Cast غیرمجاز `*(uint32_t *)&f` بفرستید چیکار کنید؟ خیلی تمیز مهارت ماژول ۰۳ و ۰۶ رو با هم ترکیب می‌کنیم:
1. با `memcpy(&bits, &floatVal, sizeof(bits))` الگوی ۳۲ بیتی IEEE-754 رو امن کپی می‌کنیم توی یه `uint32_t` (بدون شکستن `Strict Aliasing`).
2. بعد `bits` رو دقیقاً مثل یه `uint32_t` معمولی با `>> 24` و `0xFFUL` می‌چینیم توی بافر وایر!

و هر وقت قرار شد یه بافر `union` چند نوع داده مختلف رو نگه داره (مثلاً یا دما یا فشار)، **حتماً** یه `enum` برچسب (`Tag`) کنار `union` بذارید تا همیشه فقط عضو فعال خونده بشه (**Tagged Union Pattern**).

---

## اشتباهاتی که باید مراقبشان باشید

> [!CAUTION]
> 1. **ارسال مستقیم `struct` روی UART/CAN/SPI:** به خاطر تفاوت Padding (`9B` vs `12B`) و Endianness بین معماری‌ها خراب می‌شود.
> 2. **شیفت راست روی عدد علامت‌دار منفی (`int16_t >> 8`):** پیش از شیفت حتماً به `uint16_t` یا `uint32_t` کست کنید.
> 3. **فراموش‌کردن کست `(uint32_t)` قبل از `<< 16` و `<< 24`:** روی AVR شانزده بیتی بیت‌های بالایی از بین می‌روند و UB رخ می‌دهد.
> 4. **خواندن عضو غیرفعال `union`:** اگر `kind == SENSOR_TEMP_DECI_C` است، هرگز به `value.pressurePa` دست نزنید.

---

## تمرین‌ها

> ثابت‌های مرجع فریم‌ها: `M05_WIRE_SIZE = 9U`، `M05_CHECKSUM_WIRE_SIZE = 10U`، `M05_SENSOR_WIRE_SIZE = 5U`، `M05_PLAYER_NAME_LEN = 16U`، `M05_PLAYER_WIRE_SIZE = 17U`.

### تمرین ۱ (مقدماتی - بارم ۳): سریالساز Little-Endian
توابع زیر را برای سریالسازی و دیسریالسازی ساختار `TelemetryFrame` به ترتیب **Little-Endian** (بایت کم‌ارزش اول، `9` بایت) بنویسید و با نسخه Big-Endian مقایسه کنید:
<div dir="ltr">

```c
bool serializeTelemetryLe(const TelemetryFrame *frame, uint8_t *outBuf, size_t bufCapacity);
bool deserializeTelemetryLe(const uint8_t *inBuf, size_t bufLen, TelemetryFrame *outFrame);
```

</div>
- **شرایط مرزی:** کنترل `NULL` و `bufCapacity < 9U` (یا `bufLen < 9U`) و حفظ علامت `tempDeciC` منفی.

### تمرین ۲ (متوسط - بارم ۴): افزودن Checksum (XOR) به فریم (`10` بایت)
فریم Big-Endian را به `10` بایت ارتقا دهید؛ بایت دهم (`outBuf[9]`) حاصل XOR تمام ۹ بایت اول (`outBuf[0] ^ ... ^ outBuf[8]`) باشد:
<div dir="ltr">

```c
bool serializeTelemetryWithChecksum(const TelemetryFrame *frame, uint8_t *outBuf, size_t bufCapacity);
bool deserializeTelemetryWithChecksum(const uint8_t *inBuf, size_t bufLen, TelemetryFrame *outFrame);
```

</div>
- **شرایط مرزی:** اگر `bufLen < 10U` یا چک‌سام محاسبه‌شده با `inBuf[9]` برابر نبود (تغییر حتی ۱ بیت)، دیسریالساز `false` برگرداند.

### تمرین ۳ (پیشرفته - بارم ۵): سریالسازی امن `float` (IEEE-754, `4` بایت Big-Endian)
بدون کست اشاره‌گر (`*(uint32_t *)&value` ممنوع!)، نمایش IEEE-754 عدد `float` را با `memcpy` به `uint32_t` کپی و سپس به صورت ۴ بایت Big-Endian سریالسازی/دیسریالسازی کنید:
<div dir="ltr">

```c
bool serializeFloatBe(float value, uint8_t *outBuf, size_t bufCapacity);
bool deserializeFloatBe(const uint8_t *inBuf, size_t bufLen, float *outValue);
```

</div>
- **تست پیشنهادی:** اعداد منفی و اعشاری مثل `-12.75f` و `0.0f` با دقت کامل برگردند.

### تمرین ۴ (متوسط - بارم ۴): ساختار سنسور با Tagged `union` (`5` بایت)
ساختارهای زیر را برای نمایش دما یا فشار با فریم ۵ بایتی `[0]: kind (1B)` + `[1..4]: 32-bit Big-Endian value (4B)` پیاده‌سازی کنید:
<div dir="ltr">

```c
typedef enum {
    SENSOR_TEMP_DECI_C = 0,
    SENSOR_PRESSURE_PA = 1
} SensorKind;

typedef union {
    int32_t tempDeciC;
    uint32_t pressurePa;
} SensorValue;

typedef struct {
    SensorKind kind;
    SensorValue value;
} SensorReading;

bool serializeSensorReading(const SensorReading *reading, uint8_t *outBuf, size_t bufCapacity);
bool deserializeSensorReading(const uint8_t *inBuf, size_t bufLen, SensorReading *outReading);
```

</div>
- **شرایط مرزی:** رد کردن `kind` نامعتبر در هر دو تابع و خواندن **فقط** عضو فعالِ `union` مطابق `kind`.

### تمرین ۵ (پیشرفته - بارم ۵): شناسه بازیکن با `union` (`17` بایت)
مدل‌سازی شناسه دوحالته (عددی یا رشته‌ای حداکثر ۱۵ کاراکتر + `'\0'`) با فریم با طول ثابت ۱۷ بایت (`[0]: type` + `[1..16]: 4B BE numericId padded with 0` یا `16B name`):
<div dir="ltr">

```c
typedef enum {
    IDENTITY_NUMERIC_ID = 0,
    IDENTITY_NAME       = 1
} IdentityType;

typedef union {
    uint32_t numericId;
    char name[16U];
} IdentityPayload;

typedef struct {
    IdentityType type;
    IdentityPayload payload;
} PlayerIdentity;

bool serializePlayerIdentity(const PlayerIdentity *id, uint8_t *outBuf, size_t bufCapacity);
bool deserializePlayerIdentity(const uint8_t *inBuf, size_t bufLen, PlayerIdentity *outId);
```

</div>
- **شرایط مرزی:** اعتبارسنجی `type`، پرکردن بایت‌های اضافه با `0` و تضمین وجود `'\0'` در بایت آخر هنگام بازیابی نام.

---

## چک‌لیست مرور پیش از رفتن به ماژول بعد

- [ ] هیچ `struct` را مستقیماً روی بافر ارتباطی `memcpy` یا کست نمی‌کنم؛ فقط با Byte-Shift صریح و اندازه وایر ثابت کار می‌کنم.
- [ ] پیش از شیفت `<< 16` یا `<< 24` بایت را به `(uint32_t)` و پیش از شیفت راستِ عدد منفی به تایپ `unsigned` هم‌عرض کست کرده‌ام.
- [ ] برای سریالسازی `float` از `memcpy` به `uint32_t` استفاده می‌کنم نه کست اشاره‌گر.
- [ ] فایل `telemetry_codec.c` با `gcc`، `avr-gcc` و کامپایلر ARM خروجی وایر کاملاً یکسان می‌سازد.

</div>
