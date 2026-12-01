<div dir="rtl">

# ماژول ۰۵: عملیات بیتی، کار با رجیسترها و تله‌های پورتابلیتی (`Bitwise` & `Bit-Fields`)

## جراحی در مقیاس تک‌بیت: وقتی کمترین واحد آدرس‌پذیر CPU یک بایته

حافظه و رجیسترهای میکروکنترلر بایت‌بایت آدرس‌دهی میشن؛ یعنی پردازنده دستوری نداره که مستقیم بگه «فقط به بیت شماره ۵ از `PORTB` بنویس». وقتی می‌خواید پایه ۵ یه رله رو روشن کنید، مجبورید کل بایتِ ۸ بیتیِ `PORTB` رو بنویسید — توی حالی که ۷ تا پایه دیگه همون پورت ممکنه به سنسور، LED یا ماژول دیگه وصل باشن و اصلاً نباید تکون بخورن!

از طرف دیگه، فرض کنید می‌خواید تنظیمات یه مبدل ADC رو توی کمترین فضای ممکن نگه دارید:
- `channel` (۰ تا ۱۵ ← فقط ۴ بیت)
- `gain` (۰ تا ۳ ← فقط ۲ بیت)
- `mode` (۰ تا ۷ ← فقط ۳ بیت)
- `enabled` (`0` یا `1` ← فقط ۱ بیت)

اگه هر کدوم رو توی یه `uint8_t` یا `bool` جدا بذارید ۴ بایت جا می‌گیره؛ اما با بسته‌بندی بیتی، کل این ۴ تا فیلد توی فقط **۱۰ بیت** (داخل یه دونه `uint16_t`) جا میشن!

برای رسیدن به این تسلط، اول باید هر ۶ تا عملگر بیتی زبان C رو از پایه بشناسیم و بعد ببینیم چرا دو تا تله معروف (`Integer Promotion` روی AVR و `struct Bit-Fields`) توی پروژه‌های واقعی باگ‌های مرموز می‌سازن.

---

## ۱. جعبه‌ابزار ۶گانه عملگرهای بیتی (`&`, `|`, `^`, `~`, `<<`, `>>`)

قبل از اینکه بریم سراغ الگوهای رجیستری، رفتار دقیق تک‌تک این ۶ تا عملگر رو روی بیت‌های `A` و `B` ببینید:

<div dir="ltr">

```text
 A | B | A & B (AND) | A | B (OR) | A ^ B (XOR) | ~A (NOT)
---+---+-------------+------------+-------------+---------
 0 | 0 |      0      |     0      |      0      |    1
 0 | 1 |      0      |     1      |      1      |    1
 1 | 0 |      0      |     1      |      1      |    0
 1 | 1 |      1      |     1      |      0      |    0
```

</div>

توی دنیای Embedded هر کدوم از این‌ها یه کار مشخص دارن:
1. **`|` (OR — برای روشن‌کردن / `SET`):** هر بیتی با `1` OR بشه میشه `1` و هر بیتی با `0` OR بشه دست‌نخورده می‌مونه (`x | 0 == x`).
2. **`&` (AND — برای خاموش‌کردن / `CLEAR` و استخراج / `MASK`):** هر بیتی با `0` AND بشه صفر میشه و با `1` دست‌نخورده می‌مونه (`x & 1 == x`).
3. **`^` (XOR — برای برعکس‌کردن / `TOGGLE`):** هر بیتی با `1` XOR بشه برعکس میشه (`0^1=1`, `1^1=0`) و با `0` ثابت می‌مونه.
4. **`~` (Bitwise NOT — مکمل یک):** تمام `0` و `1`ها رو برعکس می‌کنه (بهترین ابزار برای ساخت ماسک پاک‌کننده!).
5. **`<<` و `>>` (Shift چپ و راست):** حرکت دادن بیت‌ها به چپ یا راست. شیفت چپ روی `1U` موقعیت بیت هدف رو می‌سازه (`1U << 5` یعنی `0b00100000`).

---

## ۲. چهار عمل طلایی روی یک بیت خاص (`SET`, `CLEAR`, `TOGGLE`, `CHECK`)

فرض کنید مقدار فعلی `PORTB` برابر `0b0100_0010` (`0x42`) هست و می‌خوایم فقط **بیت ۵** رو دستکاری کنیم. بیاید مرحله‌به‌مرحله ردیابیش کنیم:

<div dir="ltr">

```text
Initial PORTB : 0100 0010  (0x42)
Mask (1U<<5)  : 0010 0000  (0x20)
~Mask         : 1101 1111  (0xDF)

1) SET bit 5   : 0100 0010 | 0010 0000  = 0110 0010  (0x62) -> bit 5 = 1, others unchanged!
2) CLEAR bit 5 : 0110 0010 & 1101 1111  = 0100 0010  (0x42) -> bit 5 = 0, others unchanged!
3) TOGGLE bit 5: 0100 0010 ^ 0010 0000  = 0110 0010  (0x62) -> bit 5 flipped!
4) CHECK bit 5 : (0110 0010 & 0010 0000) = 0010 0000 != 0   -> returns true!
```

</div>

توی فایل [bit_ops.c](./examples/bit_ops.c) این چهار عمل رو همراه با کنترل مرز `bit >= 8U` و `NULL` خیلی تمیز و مطابق C11 پیاده کردیم:

<div dir="ltr">

```c
bool regSetBit8(uint8_t *reg, uint8_t bit) {
    if (reg == NULL || bit >= 8U) {
        return false;
    }
    *reg |= (uint8_t)(1U << bit);
    return true;
}

bool regClearBit8(uint8_t *reg, uint8_t bit) {
    if (reg == NULL || bit >= 8U) {
        return false;
    }
    *reg &= (uint8_t)(~(uint8_t)(1U << bit));
    return true;
}

bool regToggleBit8(uint8_t *reg, uint8_t bit) {
    if (reg == NULL || bit >= 8U) {
        return false;
    }
    *reg ^= (uint8_t)(1U << bit);
    return true;
}

bool regIsBitSet8(uint8_t reg, uint8_t bit) {
    if (bit >= 8U) {
        return false;
    }
    return (reg & (uint8_t)(1U << bit)) != 0U;
}
```

</div>

### چرا توی `regClearBit8` دو بار `(uint8_t)` نوشتیم؟ (تله `Integer Promotion`)
این یکی از مهم‌ترین نکات C11 زیر فلگ `-Wconversion` و روی AVR ۱۶ بیتی هست!
وقتی می‌نویسید `uint8_t mask = (uint8_t)(1U << 5);` و بعد `~mask` حساب می‌کنید، استاندارد C قبل از اعمال `~`، تایپ کوچیک `uint8_t` رو خودکار ارتقا میده به **`int`** (۱۶ بیتی روی AVR و ۳۲ بیتی روی PC/ARM)!
- مقدار `mask` توی قالب `int` میشه `0x0020`.
- حاصل `~mask` میشه `0xFFDF` (روی AVR) یا `0xFFFFFFDF` (روی PC) که یه عدد منفی از نوع `int` هست!
- حالا اگه بنویسید `*reg &= ~mask;`، کامپایلر زیر `-Wconversion` سریع مچتون رو می‌گیره چون دارید یه `int` بزرگ‌تر رو می‌ریزید توی `uint8_t`. با نوشتن `(uint8_t)(~mask)` دقیقاً به کامپایلر می‌گیم برش ۸ بیتی (`0xDF`) عمدی و ایمنه.

> **قانون `1U` در برابر `1UL`:**
> - برای رجیسترهای ۸ و ۱۶ بیتی (AVR)، `1U << bit` کافیه.
> - برای رجیسترهای ۳۲ بیتی (مثل **STM32 / ARM Cortex-M** که بیت `21` یا `31` رو شیفت می‌دید)، **حتماً `1UL << bit` بنویسید**! چون روی AVR عدد `1U` فقط ۱۶ بیتیه و `1U << 20` رفتار تعریف‌نشده (`UB`) می‌سازه.

---

## ۳. بسته‌بندی و استخراج فیلدهای چندبیتی (`Pack` & `Unpack`)

حالا بیاید ساختار `SensorConfig` رو توی یه کلمه ۱۶ بیتی جا بدیم. اول نقشه دقیق بیت‌ها رو روی کاغذ می‌کشیم:

<div dir="ltr">

```text
Bit:  15..10   |   9    |  8  7  6  |  5  4  |  3  2  1  0
      ---------+--------+-----------+--------+-------------
      unused   |enable  |   mode    |  gain  |   channel
      (0)      | (1b)   |   (3b)    |  (2b)  |    (4b)
```

</div>

به کد واقعی `packSensorConfig` توی [bit_ops.c](./examples/bit_ops.c) و ردیابی عددی برای `channel=5 (0b0101)`، `gain=2 (0b10)`، `mode=3 (0b011)` و `enabled=true (1)` نگاه کنید:

<div dir="ltr">

```c
bool packSensorConfig(const SensorConfig *cfg, uint16_t *outWord) {
    if (cfg == NULL || outWord == NULL) {
        return false;
    }
    if (cfg->channel > 15U || cfg->gain > 3U || cfg->mode > 7U) {
        return false;
    }
    uint16_t packed = 0U;
    packed = (uint16_t)(packed | (((unsigned int)cfg->channel & 0x0FU) << 0U));
    packed = (uint16_t)(packed | (((unsigned int)cfg->gain & 0x03U) << 4U));
    packed = (uint16_t)(packed | (((unsigned int)cfg->mode & 0x07U) << 6U));
    if (cfg->enabled) {
        packed = (uint16_t)(packed | (1U << 9U));
    }
    *outWord = packed;
    return true;
}
```

</div>

<div dir="ltr">

```text
channel = 5  -> 0000 0000 0000 0101  (<< 0) = 0x0005
gain    = 2  -> 0000 0000 0010 0000  (<< 4) = 0x0020
mode    = 3  -> 0000 0000 1100 0000  (<< 6) = 0x00C0
enabled = 1  -> 0000 0010 0000 0000  (<< 9) = 0x0200
---------------------------------------------------- OR
packed       =  0000 0010 1110 0101         = 0x02E5!
```

</div>

و موقع **خوندن (`Unpack`)**: خیلی راحت هر فیلد رو به اندازه آفستش می‌کشیم سمت راست (`>>`) و با ماسک عرض خودش (`& 0x07U`) بیت‌های بالایی رو پاک می‌کنیم:

<div dir="ltr">

```c
outCfg->mode = (uint8_t)(((unsigned int)word >> 6U) & 0x07U);
```

</div>

### جایگزینی یه فیلد چندبیتی وسط رجیستر (`Insert Bit Field`)
اگه توی رجیستر ۳۲ بیتی فقط بخواید بیت‌های `[startBit + width - 1 : startBit]` رو بدون دست زدن به بقیه بیت‌ها عوض کنید، این ۳ تا قدم رو برید:
1. ساخت ماسک به عرض `width`: اگه `width == 32U` ماسک میشه `0xFFFFFFFFUL` وگرنه `(UINT32_C(1) << width) - 1UL`.
2. **اول بیت‌های قبلی اون فیلد رو پاک کنید:** `*reg &= ~(mask << startBit);` (اگه فقط OR کنید، بیت‌های `1` قبلی باقی می‌مونن!).
3. **حالا مقدار جدید رو بنویسید:** `*reg |= ((fieldVal & mask) << startBit);`

#### مقایسه زنده اسمبلی عملیات بیتی روی Godbolt (`x86-64` در برابر `AVR`)
توی لینک زیر می‌تونید ببینید `clearBitSafe` و `packAdcCfg` توی اسمبلی `x86-64` و `AVR` چه دستورالعمل‌های تمیزی تولید می‌کنن:
- [مقایسه زنده Bitwise & Pack در Godbolt (x86-64 gcc vs AVR gcc)](https://godbolt.org/clientstate/eyJzZXNzaW9ucyI6W3siaWQiOjEsImxhbmd1YWdlIjoiYyIsInNvdXJjZSI6IiNpbmNsdWRlIDxzdGRpbnQuaD5cblxudWludDhfdCBjbGVhckJpdFNhZmUodWludDhfdCByZWcsIHVpbnQ4X3QgYml0KSB7XG4gICAgcmV0dXJuICh1aW50OF90KShyZWcgJiAodWludDhfdCkofih1aW50OF90KSgxVSA8PCBiaXQpKSk7XG59XG5cbnVpbnQzMl90IHBhY2tBZGNDZmcodWludDhfdCBjaCwgdWludDhfdCBnYWluLCB1aW50OF90IG1vZGUpIHtcbiAgICByZXR1cm4gKCh1aW50MzJfdCkoY2ggJiAweDBGVSkpIHxcbiAgICAgICAgICAgKCh1aW50MzJfdCkoZ2FpbiAmIDB4MDNVKSA8PCA0VSkgfFxuICAgICAgICAgICAoKHVpbnQzMl90KShtb2RlICYgMHgwN1UpIDw8IDZVKTtcbn1cbiIsImNvbXBpbGVycyI6W3siaWQiOiJjZzE0MiIsIm9wdGlvbnMiOiItc3RkPWMxMSAtTzIgLVdhbGwgLVdleHRyYSJ9LHsiaWQiOiJjYXZyZzE0MjAiLCJvcHRpb25zIjoiLW1tY3U9YXRtZWdhMzI4cCAtc3RkPWMxMSAtT3MgLVdhbGwgLVdleHRyYSJ9XX1dfQ)

---

## ۴. چرا `struct` Bit-Fields ممنوعه؟ (و نکته طلایی `GPIOx->BSRR` توی STM32)

ممکنه توی کتاب‌های قدیمی دیده باشید برای چیدمان بالا می‌نویسن:
```c
/* توی درایورهای رجیستری و پروتکل‌های باینری ممنوع! */
struct BadCfg { uint16_t channel : 4; uint16_t gain : 2; };
```
چرا توی سیستم‌های نهفته حرفه‌ای سمت `struct` Bit-fields نمیریم؟
1. **ترتیب چیدمان غیرپورتابله:** استاندارد C اصلاً تضمین نمی‌کنه فیلد اول از LSB (`بیت 0`) شروع بشه یا MSB (`بیت 15`)؛ توی کامپایلرها و معماری‌های مختلف جای بیت‌ها برعکس میشه!
2. **دسترسی Read-Modify-Write نامرئی روی سخت‌افزار:** وقتی فقط یه بیت از Bit-field رو می‌نویسید، کامپایلر کل کلمه رو از رجیستر می‌خونه، عوضش می‌کنه و برمی‌گردونه؛ که اگه وسطش وقفه بیاد یا رجیستر از نوع Write-1-to-Clear باشه، سخت‌افزار قاطی می‌کنه.

> [!NOTE]
> **نکته معماری ARM Cortex-M / STM32 (`GPIOx->BSRR` بدون Read-Modify-Write):**
> توی **AVR (۸ بیتی)** برای روشن کردن پایه ۵ می‌نویسیم `PORTB |= (1U << 5U)` که خودش سه مرحله است: بخوان، OR کن، بنویس (**Read-Modify-Write**). اگه دقیقاً وسط این سه مرحله یه وقفه (`ISR`) بیاد و پایه دیگه‌ای از `PORTB` رو عوض کنه، نوشتنِ `main` تغییرِ وقفه رو پاک می‌کنه!
>
> توی **STM32 (ARM Cortex-M)** یه رجیستر باهوش ۳۲ بیتی به اسم **`GPIOx->BSRR`** (Bit Set/Reset Register) داریم:
> - اگه توی **۱۶ بیت پایینش (`[15:0]`)** بیت `pin` رو `1` بنویسید، پایه روشن میشه (`BSRR = (1UL << pin)`).
> - اگه توی **۱۶ بیت بالاش (`[31:16]`)** بیت `pin + 16` رو `1` بنویسید، پایه خاموش میشه (`BSRR = (1UL << (pin + 16U))`).
> - بیت‌های `0` هیچ اثری ندارن! یعنی با **یه نوشتن اتمیک** بدون خوندن مقدار قبلی و بدون بستن وقفه‌ها، پایه‌های دلخواهتون روشن یا خاموش میشن. (توی مثال `stm32BsrrApply` دقیقاً همین سخت‌افزار رو شبیه‌سازی کردیم.)

خروجی واقعی مثال [m05_bitwise_demo.c](./examples/m05_bitwise_demo.c) روی Host:

<!-- OUTPUT_START:m05_bitwise_demo -->
<div dir="ltr">

```text
AVR-style 8-bit reg PORTB=0x20 (bit5=1)
Packed config=0x02E5 -> ch=5 gain=2 mode=3 en=1
STM32 simulated ODR after BSRR=0x00002080
```

</div>
<!-- OUTPUT_END:m05_bitwise_demo -->

خروجی واقعی شبیه‌سازی AVR ([avr/avr_main.c](./avr/avr_main.c)) روی `ATmega328P` (`simavr` / UART):

<!-- OUTPUT_START:avr_m05_bitwise -->
<div dir="ltr">

```text
AVR Bitwise: PORTB=0x20 cfg=0x02E5
```

</div>
<!-- OUTPUT_END:avr_m05_bitwise -->

---

## اشتباهاتی که باید مراقبشان باشید

> [!CAUTION]
> 1. **نوشتن `1 << bit` بدون `U`/`UL`:** روی اعداد علامت‌دار، شیفت دادن به بیت علامت (`1 << 15` روی AVR یا `1 << 31` روی PC/STM32) رفتار تعریف‌نشده (`UB`) دارد! همیشه برای ۱۶ بیت `1U` و برای ۳۲ بیت `1UL` یا `UINT32_C(1)` بنویسید.
> 2. **فراموش‌کردن کست بعد از `~` روی `uint8_t`/`uint16_t`:** عملگر `~` مقدار را به `int` ارتقا می‌دهد؛ پس بنویسید `(uint8_t)(~(uint8_t)(1U << bit))`.
> 3. **شیفت چپ/راست به اندازه عرض یا بیشتر از عرض تایپ (`reg << 32`):** در C شیفت به اندازه `>= 32` روی عدد ۳۲ بیتی UB است! همیشه پیش از شیفت چک کنید `width > 0U && startBit < 32U && width <= 32U - startBit`.
> 4. **شیفت راست روی عدد علامت‌دار منفی (`int16_t >> 4`):** همیشه فقط روی تایپ‌های `unsigned` شیفت راست انجام دهید.

---

## تمرین‌ها

> تمام تمرین‌ها باید با `-std=c11 -Wall -Wextra -Werror -Wconversion -pedantic` و **بدون `struct` Bit-fields** پیاده‌سازی شوند.

### تمرین ۱ (مقدماتی - بارم ۲): شمارش بیت‌های روشن در رجیستر ۳۲ بیتی
تابعی بنویسید که تعداد بیت‌های `1` در یک مقدار `uint32_t` را برگرداند:
<div dir="ltr">

```c
uint8_t countSetBits32(uint32_t value);
```

</div>
- **شرایط مرزی و تست:** تست روی `0U` (`0`), `UINT32_C(1) << 31` (`1`) و `0xFFFFFFFFUL` (`32`).

### تمرین ۲ (متوسط - بارم ۵): خواندن و نوشتن ایمن فیلد چندبیتی در رجیستر ۳۲ بیتی
دو تابع زیر را بدون `UB` در شیفت `32` بیتی و بدون تغییر بیت‌های همسایه بنویسید:
<div dir="ltr">

```c
bool extractBitField32(uint32_t reg, uint8_t startBit, uint8_t width, uint32_t *outVal);
bool insertBitField32(uint32_t *reg, uint8_t startBit, uint8_t width, uint32_t fieldVal);
```

</div>
- **شرایط مرزی:** اگر `outVal == NULL` یا `reg == NULL` یا `width == 0U` یا `width > 32U` یا `startBit > 32U - width` بود `false` برگرداند. در `insertBitField32` اگر `width < 32U` بود و `fieldVal > ((UINT32_C(1) << width) - 1U)` بود، مقدار نامعتبر را رد کند (`false`) و بیت‌های قبلی فیلد قبل از OR پاک شوند.

### تمرین ۳ (مقدماتی - بارم ۳): معکوس‌کردن ترتیب ۸ بیت (`reverseBits8`)
تابعی بنویسید که ترتیب بیت‌های یک بایت را معکوس کند (بیت `0` جای `7`، بیت `1` جای `6` و ...):
<div dir="ltr">

```c
uint8_t reverseBits8(uint8_t value);
```

</div>
- **تست پیشنهادی:** ورودی `0xB0U` (`0b10110000`) باید دقیقاً `0x0DU` (`0b00001101`) شود؛ `0x00U -> 0x00U` و `0xFFU -> 0xFFU`.

### تمرین ۴ (متوسط - بارم ۴): بسته‌بندی تاریخ RTC در ۲ بایت
دو تابع زیر را برای فشرده‌سازی و بازیابی تاریخ در یک عدد ۱۶ بیتی با چیدمان `[15:9] سال (0..127)`، `[8:5] ماه (1..12)` و `[4:0] روز (1..31)` پیاده‌سازی کنید:
<div dir="ltr">

```c
bool packRtcDate(uint8_t yearOffset, uint8_t month, uint8_t day, uint16_t *outPacked);
bool unpackRtcDate(uint16_t packed, uint8_t *outYearOffset, uint8_t *outMonth, uint8_t *outDay);
```

</div>
- **شرایط مرزی:** چک `NULL`، رد `yearOffset > 127U`، `month < 1U || month > 12U`، `day < 1U || day > 31U` در `packRtcDate` (و در `unpackRtcDate` اگر ماه یا روز استخراج‌شده خارج از بازه معتبر بود `false` برگرداند).

### تمرین ۵ (متوسط - بارم ۴): شبیه‌سازی رجیستر `GPIOx->BSRR` در STM32
تابعی بنویسید که رفتار واقعی رجیستر `BSRR` روی یک متغیر شبیه‌سازی‌شده `odrReg` اعمال کند:
<div dir="ltr">

```c
bool applyStm32Bsrr(uint32_t *odrReg, uint32_t bsrrValue);
```

</div>
- **شرایط مرزی:** اگر `odrReg == NULL` بود `false`. ۱۶ بیت پایین `bsrrValue` (`[15:0]`) پایه‌ها را `1` (Set) و ۱۶ بیت بالا (`[31:16]`) پایه‌ها را `0` (Reset) کنند؛ و طبق دیتاشیت STM32 در صورت `1` بودن هم‌زمان Set و Reset روی یک پایه، **Set اولویت دارد** (`(*odrReg & ~resetMask) | setMask`).

---

## چک‌لیست مرور پیش از رفتن به ماژول بعد

- [ ] هر ۶ عملگر بیتی (`&`, `|`, `^`, `~`, `<<`, `>>`) و دلیل دو بار کست `(uint8_t)(~(uint8_t)...)` زیر `-Wconversion` را کامل می‌دانم.
- [ ] برای شیفت‌های ۸/۱۶ بیتی از `1U` و برای ۳۲ بیتی از `1UL` یا `UINT32_C(1)` استفاده می‌کنم و هرگز به اندازه `>= width` شیفت نمی‌دهم.
- [ ] می‌دانم چرا `struct` Bit-fields در I/O و فریم‌های ارتباطی غیرپورتابل است و همیشه از Mask/Shift استفاده می‌کنم.
- [ ] تفاوت Read-Modify-Write روی `PORTB` در AVR با نوشتن اتمیک `GPIOx->BSRR` در STM32 را می‌دانم.

</div>
