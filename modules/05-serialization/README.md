<div dir="rtl">

# ماژول ۰۵: سریالسازی و دیسریالسازی پورتابل (`Windows ↔ AVR`)

## خب دوستان، چرا فرستادن مستقیم بایت‌های یک `struct` خراب میشه؟

توی ماژول قبل دیدیم که یه `struct` روی کامپیوتر ممکنه بین فیلدهاش بایت‌های خالی (`Padding`) داشته باشه. حالا تصور کنید یه گره سنسور روی **AVR** اطلاعات رو توی ساختار `TelemetryFrame` جمع کرده و می‌خواد از طریق پورت سریال (`UART`) بفرسته برای برنامه **ویندوز**. اگه ساده‌ترین راه‌حل به ذهنمون برسه و بنویسیم:

<div dir="ltr">

```c
/* این کار بین ویندوز و AVR قشنگ خراب میشه! */
uartSendBytes((const uint8_t *)&frame, sizeof(frame));
```

</div>

به نظرتون سمت گیرنده چی تحویل می‌گیره؟ سه تا فاجعه هم‌زمان اتفاق می‌افته:
1. **اختلاف سایز و Padding:** روی AVR ساختار `TelemetryFrame` دقیقاً **۹ بایت**ه، اما همون `struct` روی ویندوز به‌خاطر تراز حافظه میشه **۱۲ بایت**! سمت گیرنده بایت‌های زباله Padding رو جای داده‌های واقعی می‌خونه.
2. **اختلاف ترتیب بایت‌ها (`Endianness`):** پردازنده‌های x86 و AVR به شکل Little-Endian (بایت کم‌ارزش اول) داده رو نگه می‌دارن، اما خیلی از پروتکل‌های شبکه و صنعتی Big-Endian (بایت پرارزش اول) هستن.
3. **خطر `Unaligned Access`:** اگه بافر بایتی `uint8_t *` رو مستقیم کست کنید به `(TelemetryFrame *)`، روی پردازنده‌های ARM ممکنه کل سیستم کرش کنه.

---

## دو تا روش داریم: `Byte-Shift` پورتابل در برابر `Overlay` (`union` / Pointer Cast)

### ۱. روش `Overlay` با `union` (وابسته به معماری)
توی `union` همه فیلدها یه جای مشترک توی حافظه دارن. اگه یه `Overlay16` بسازیم که هم `uint16_t fullValue` داشته باشه و هم `uint8_t rawBytes[2]`، می‌تونیم بفهمیم پردازنده‌مون Little-Endian هست یا Big-Endian؛ اما چون این روش کاملاً به چیدمان بایت‌های CPU و Padding گره خورده، برای فرستادن داده بین دو تا دستگاه مختلف اصلاً امن نیست.

### ۲. روش کلاسیک `Byte-Shift` و `Bitmask` (۱۰۰٪ پورتابل)
به‌جای اینکه حافظه خام رو کپی کنیم، میایم هر فیلد رو با شیفت (`>>` و `<<`) و ماسک (`& 0xFFU`) با یه ترتیب ثابت و توافق‌شده (مثلاً Big-Endian) تکه‌تکه می‌چینیم توی یه آرایه `uint8_t` با اندازه دقیق `TELEMETRY_WIRE_SIZE` (`9` بایت):

<div dir="ltr">

```text
TelemetryFrame (Host RAM: 12B | AVR RAM: 9B)
   |
   | serializeTelemetryBe() [Big-Endian Bitwise Shift]
   v
Wire Frame (ALWAYS 9 bytes on every CPU):
[0]: nodeId (8-bit)
[1]: voltageMv >> 8   (MSB)
[2]: voltageMv & 0xFF (LSB)
[3]: tempDeciC >> 8   (MSB, cast via uint16_t)
[4]: tempDeciC & 0xFF (LSB)
[5..8]: uptimeSec (MSB -> LSB)
```

</div>

فایل‌های [telemetry_codec.h](./examples/telemetry_codec.h)، [telemetry_codec.c](./examples/telemetry_codec.c) و [m05_serialization_demo.c](./examples/m05_serialization_demo.c) این روش رو پیاده کردن. جالبیش اینجاست که همین کد بدون هیچ تغییری توی نسخه AVR ([avr/avr_main.c](./avr/avr_main.c)) هم دقیقاً همون ۹ بایت رو تولید می‌کنه!

<!-- OUTPUT_START:m05_serialization_demo -->
<div dir="ltr">

```text
Host sizeof(TelemetryFrame) = 12 bytes (includes padding!)
Portable wire frame size    = 9 bytes
Wire bytes (Big-Endian)     : 2A 13 79 FF 83 01 02 03 04
Decoded: node=0x2A, v=4985 mV, temp=-125 dC, up=0x01020304
Host Overlay16 bytes for 0x1234: [34, 12] (Little-Endian)
```

</div>
<!-- OUTPUT_END:m05_serialization_demo -->

خروجی شبیه‌سازی‌شده نسخه AVR ([avr/avr_main.c](./avr/avr_main.c)) روی `ATmega328P` (`simavr` / UART):

<!-- OUTPUT_START:avr_m05_serialization -->
<div dir="ltr">

```text
AVR sizeof(TelemetryFrame)=9, WireSize=9
AVR Wire: 2A 13 79 FF 83 01 02 03 04
AVR Decoded: node=0x2A v=4985 t=-125
```

</div>
<!-- OUTPUT_END:avr_m05_serialization -->

---

## اشتباهاتی که باید مراقبشون باشید

> [!CAUTION]
> 1. **شیفت راست روی عدد علامت‌دار منفی (`int16_t >> 8`):** نتیجه در استاندارد C قطعی نیست؛ پیش از شیفت، عدد منفی را به تایپ بدون علامت هم‌عرض کست کنید (`uint16_t tempBits = (uint16_t)frame->tempDeciC;`).
> 2. **پراموشن ۱۶ بیتی روی AVR:** در AVR عرض `int` شانزده بیت است! اگر بنویسید `inBuf[5] << 24`، عدد از بین می‌رود! همیشه برای مقادیر ۳۲ بیتی ابتدا به `(uint32_t)` کست کنید و بعد شیفت دهید.
> 3. **خواندن عضو غیرفعال `union`:** در ساختارهای `union` هم‌زمان چند عضو ناسازگار را ننویسید و نخوانید؛ از یک فیلد `enum` کنار `union` استفاده کنید تا مشخص باشد کدام عضو معتبر است.

---

## تمرین‌ها

| شماره | سوال و نیازمندی | نکات و شرایط مرزی | بارم |
|---|---|---|---|
| **۱** | **سریالساز Little-Endian:** نوشتن `serializeTelemetryLe` و `deserializeTelemetryLe` و مقایسه بایت‌های خروجی با نسخه Big-Endian. | کنترل `NULL` و `bufCapacity < TELEMETRY_WIRE_SIZE`. | ۳ |
| **۲** | **اضافه کردن Checksum (XOR) به فریم:** افزودن ۱ بایت چک‌سام به انتهای فریم و رد کردن فریم دستکاری‌شده در دیسریالساز. | تست با تغییر ۱ بیت از بافر و انتظار بازگشت `false`. | ۴ |
| **۳** | **سریالسازی عدد اعشاری (`float`):** کپی نمایش IEEE-754 با `memcpy` به `uint32_t` و سپس انتقال پورتابل با Byte-Shift (بدون Pointer Cast غیرمجاز). | تست اعداد منفی و اعشاری مثل `-12.75f`. | ۵ |
| **۴** | **ساختار سنسور با `union` + `enum` (`SensorReading`):** نگهداری دما یا فشار در یک `union` با برچسب `SensorKind` و تبدیل به فریم ۵ بایتی. | خواندن فقط عضو فعال مطابق `kind`. | ۴ |
| **۵** | **شناسه بازیکن با `union` (`PlayerIdentity`):** نگهداری نام (`char name[16]`) یا شناسه عددی (`uint32_t`) همراه با `IdentityType` و سریالسازی به فریم با طول ثابت. | بستن ایمن رشته با `'\0'` هنگام بازگشایی. | ۵ |

---

## چک‌لیست مرور پیش از رفتن به ماژول بعد

- [ ] هیچ `struct` مستقیماً با `memcpy` روی بافر ارتباطی ریخته نشده است.
- [ ] پیش از شیفت `<< 16` یا `<< 24` بایت به `uint32_t` تبدیل شده است.
- [ ] اعداد منفی پیش از شیفت به تایپ Unsigned هم‌عرض تبدیل شده‌اند.
- [ ] فایل `telemetry_codec.c` هم با `gcc` و هم با `avr-gcc` یکسان کامپایل می‌شود.

</div>
