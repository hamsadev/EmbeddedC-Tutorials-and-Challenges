<div dir="rtl">

# ماژول ۰۱: استاندارد کد خوب، `<stdint.h>` و قابلیت حمل (`Portability`)

## معمای خروجی متناقض: چرا کد سالم روی لپ‌تاپ، توی AVR عدد منفی میده؟

یه خط کد ساده روی لپ‌تاپ ویندوزی خودتون می‌نویسید که قراره توان مصرفی یه سنسور ۵ ولتی با جریان ۲۵۰ میلی‌آمپر رو حساب کنه:

<div dir="ltr">

```c
int voltageMv = 5000;
int currentMa = 250;
int powerMw = voltageMv * currentMa; /* روی PC: 1,250,000؛ روی AVR: عدد عجیب! */
```

</div>

وقتی برنامه رو روی ویندوز تست می‌کنید، عدد `1250000` تر و تمیز چاپ میشه و کامپایلر هم حتی یه اخطار کوچیک نمیده. اما به محض اینکه همین سه خط رو می‌برید روی یه میکروکنترلر **ATmega328P (AVR)**، می‌بینید یه عدد عجیب یا حتی منفی توی خروجی ظاهر شده!

پشت صحنه در سطح بایت‌ها چه خبره؟
- روی ویندوز یا لینوکس، نوع خام `int` معمولاً **۳۲ بیتی** (`4` بایت) هست و تا `+2,147,483,647` جا داره.
- اما روی میکروکنترلر ۸ بیتی AVR، نوع `int` فقط **۱۶ بیتی** (`2` بایت) هست و سقف مقدار مثبتش فقط **`+32,767`** هست!
- حاصل `5000 * 250 = 1,250,000` (یعنی `0x001312D0`) اصلاً توی ظرف ۱۶ بیتی جا نمیشه؛ بیت‌های بالایی بریده میشن و یا در جمع‌های بزرگ‌تر مثل `30000 + 5000 = 35000` بیت علامت `1` میشه و عدد میره توی منفی!

بیاید سرریز جمع `30000 + 5000` رو روی ۱۶ بیت باینری با هم ردیابی کنیم تا دقیقاً ببینیم چرا توی خروجی مثال اول **`-30536`** چاپ میشه:

<div dir="ltr">

```text
  30000 in 16-bit binary : 0111 0101 0011 0000  (0x7530, sign bit = 0 -> +30000)
+  5000 in 16-bit binary : 0001 0011 1000 1000  (0x1388)
---------------------------------------------------------------------------
= 35000 in 16-bit binary : 1000 1000 1011 1000  (0x88B8, sign bit = 1 -> NEGATIVE!)

In Two's Complement (16-bit signed):
  35000 - 65536 = -30536
```

</div>

به این اتفاق میگن **سرریز (`Overflow / Wraparound`)**. توی دنیای سیستم‌های نهفته، کدی که فقط روی لپ‌تاپ خودمون درست کار کنه به درد نمی‌خوره؛ کد باید روی هر پردازنده‌ای دقیق، قابل پیش‌بینی و **قابل حمل (`Portable`)** باشه.

> [!NOTE]
> **نکته معماری ARM Cortex-M / STM32:** روی میکروکنترلرهای ۳۲ بیتی **STM32 (ARM Cortex-M)** هم مثل ویندوز و لینوکس، `int` و اشاره‌گرها **۴ بایتی (۳۲ بیتی)** هستن. برای همین خیلی وقت‌ها کدی که با `int` خام روی STM32 نوشتید بدون خطا کار می‌کنه، اما به محض بردن روی یه تراشه ۸ یا ۱۶ بیتی می‌شکنه! استفاده از `<stdint.h>` خیالمون رو راحت می‌کنه که کد روی PC، AVR و STM32 رفتار یکسانی داشته باشه.

---

## ۱. تایپ‌های عرض‌ثابت (`<stdint.h>`، `<stdbool.h>` و `<inttypes.h>`)

برای اینکه دیگه هیچ‌وقت حدس نزنیم `int` یا `long` روی پردازنده بعدی چند بایت قراره باشه، میایم سراغ کتابخانه استاندارد `<stdint.h>`. اسم هر تایپ دقیقاً تعداد بیت و علامت‌دار یا بی‌علامت بودنش رو بهمون میگه:

<div dir="ltr">

```text
+-------------+--------+---------------------------------+-------------------------+
| Fixed Type  | Width  | Range                           | Print Macro (<inttypes>) |
+-------------+--------+---------------------------------+-------------------------+
| uint8_t     | 1 byte | 0 .. 255                        | PRIu8                   |
| int8_t      | 1 byte | -128 .. 127                     | PRId8                   |
| uint16_t    | 2 byte | 0 .. 65,535                     | PRIu16                  |
| int16_t     | 2 byte | -32,768 .. 32,767               | PRId16                  |
| uint32_t    | 4 byte | 0 .. 4,294,967,295              | PRIu32                  |
| int32_t     | 4 byte | -2,147,483,648 .. 2,147,483,647 | PRId32                  |
+-------------+--------+---------------------------------+-------------------------+
```

</div>

دو تا همراه خیلی مهم کنار `<stdint.h>` هم داریم:
1. **`<stdbool.h>`:** به جای پرچم‌های گنگ مثل `int flag = 1;` میایم می‌نویسیم `bool isReady = true;` تا هر کی کد رو خوند توی یه نگاه بفهمه این متغیر فقط یه وضعیت منطقیه.
2. **`<inttypes.h>` و `%zu` برای چاپ پورتابل:** یه نکته خیلی مهم اینه که روی AVR نوع `int32_t` معادل `long` هست، ولی روی PC معادل `int`! پس اگه بنویسید `printf("%d", val32)` روی یکی از دو تا پلتفرم اخطار `-Wformat` می‌گیرید. ماکروهای `<inttypes.h>` این دردسر رو کامل حل می‌کنن:

<div dir="ltr">

```c
uint16_t raw = 512U;
int32_t energyMj = 75000;
printf("raw=%" PRIu16 ", energy=%" PRId32 ", bytes=%zu\n",
       raw, energyMj, sizeof(energyMj));
```

</div>

حالا به کد واقعی [m01_int_overflow_trap.c](./examples/m01_int_overflow_trap.c) نگاه کنید که چطور با کست صریح **قبل از ضرب** (`(int32_t)voltageMv * (int32_t)currentMa`) جلوی سرریز ۱۶ بیتی روی AVR رو می‌گیره:

<div dir="ltr">

```c
int32_t accumulateEnergyMillijoules(uint16_t voltageMv, uint16_t currentMa, uint16_t seconds) {
    /* تبدیل صریح به 32 بیت قبل از ضرب، مانع سرریز در AVR 16بیتی می‌شود */
    return (int32_t)voltageMv * (int32_t)currentMa / 1000 * (int32_t)seconds;
}
```

</div>

خروجی واقعی این برنامه دقیقاً همون `-30536` که حساب کردیم و جمع امن ۳۲ بیتی رو نشون میده:

<!-- OUTPUT_START:m01_int_overflow_trap -->
<div dir="ltr">

```text
sizeof(uint8_t)=1, sizeof(uint16_t)=2, sizeof(int32_t)=4
16-bit wraparound result : -30536
32-bit fixed-width result: 35000
Accumulated energy (mJ)  : 75000
```

</div>
<!-- OUTPUT_END:m01_int_overflow_trap -->

#### مقایسه زنده اسمبلی `int` خام و `int32_t` روی Godbolt (`x86-64` در برابر `AVR`)
بیاید توی مرورگر به چشم خودمون ببینیم چطور `powerBroken` روی `AVR` ضرب ۱۶ بیتی می‌زنه ولی `powerSafe` روی هر دو معماری دقیقاً ۳۲ بیتی محاسبه میشه:
- [مقایسه زنده عرض `int` و سرریز روی Godbolt (x86-64 gcc vs AVR gcc)](https://godbolt.org/clientstate/eyJzZXNzaW9ucyI6W3siaWQiOjEsImxhbmd1YWdlIjoiYyIsInNvdXJjZSI6IiNpbmNsdWRlIDxzdGRpbnQuaD5cblxuaW50IHBvd2VyQnJva2VuKGludCB2TXYsIGludCBjTWEpIHtcbiAgICByZXR1cm4gdk12ICogY01hOyAvKiBPbiBBVlI6IDE2LWJpdCBtdWwhIDUwMDAqMjUwIG92ZXJmbG93cyEgKi9cbn1cblxuaW50MzJfdCBwb3dlclNhZmUodWludDE2X3Qgdk12LCB1aW50MTZfdCBjTWEpIHtcbiAgICByZXR1cm4gKGludDMyX3Qpdk12ICogKGludDMyX3QpY01hOyAvKiAzMi1iaXQgbXVsIG9uIGJvdGggUEMgJiBBVlIgKi9cbn1cbiIsImNvbXBpbGVycyI6W3siaWQiOiJjZzE0MiIsIm9wdGlvbnMiOiItc3RkPWMxMSAtTzIgLVdhbGwgLVdleHRyYSJ9LHsiaWQiOiJjYXZyZzE0MjAiLCJvcHRpb25zIjoiLW1tY3U9YXRtZWdhMzI4cCAtc3RkPWMxMSAtT3MgLVdhbGwgLVdleHRyYSJ9XX1dfQ)

---

## ۲. سپر دفاعی کامپایلر رو روشن کنید! (C11 Strict Flags)

یه نکته خیلی خوب توی C اینه که بخش بزرگی از باگ‌های زمان اجرا رو خودِ کامپایلر همین الان می‌بینه، اما چون سخت‌گیریش خاموشه چیزی بهمون نمیگه! توی کل این دوره کدهامون رو با فلگ‌های زیر کامپایل می‌کنیم تا بدون هیچ هشداری بیلد بشن:

<div dir="ltr">

```bash
gcc -std=c11 -Wall -Wextra -Werror -Wconversion -pedantic main.c -o main
```

</div>

هر کدوم از این پرچم‌ها یه نقش نگهبان دارن:
- **`-std=c11`:** خیالمون رو راحت می‌کنه که کد طبق استاندارد رسمی ISO C11 نوشته شده و به پسوندهای غیرپورتابل وابسته نیست.
- **`-Wall -Wextra`:** متغیرهای استفاده‌نشده، مقایسه‌های مشکوک علامت‌دار با بی‌علامت و شاخه‌های بدون خروجی رو لو میده.
- **`-Wconversion`:** دقیقاً مچمون رو می‌گیره اگه احتمال ازدست‌رفتن بیت یا تغییر علامت وجود داشته باشه (مثلاً ریختن `uint32_t` توی `uint16_t` یا فراموش‌کردن پسوند `U`).
- **`-pedantic`:** سخت‌گیری روی سینتکس استاندارد ISO C (مثلاً جلوگیری از آرایه‌های خالی یا رفتارهای غیراستاندارد GNU).
- **`-Werror`:** هر هشداری رو تبدیل به خطای قطعی کامپایل می‌کنه؛ یعنی تا تک‌تک اخطارها برطرف نشن، کد اجازه اجرا پیدا نمی‌کنه.

---

## ۳. کد خوب توی Embedded C یعنی چی؟ (معیارهای ۸گانه ما)

وقتی میگیم یه تیکه کد «مهندسی و تمیز» نوشته شده، فقط منظورمون این نیست که خروجی درست چاپ کنه؛ توی کل این دوره از روی این ۸ تا خط‌کش کدهامون رو قضاوت می‌کنیم:

| ویژگی | در عمل یعنی چه؟ | نمونه ضعیف | نمونه استاندارد |
|---|---|---|---|
| **۱. خوانایی (`Readability`)** | کد بدون توضیح اضافه منظورش را برساند؛ نام‌گذاری `camelCase` و بدون اعداد جادویی | `if (x > 75)` | `if (boardTempC >= OVER_TEMP_THRESHOLD_C)` |
| **۲. پیمانه‌ای بودن (`Modularity`)** | تقسیم کارها به توابع کوچک با یک وظیفه روشن | نوشتن تمام منطق داخل `main()` | جداسازی `isAdcSampleValid()` و `convertAdcToMillivolts()` |
| **۳. قابلیت حمل (`Portability`)** | بی‌نیاز از عرض کلمه CPU؛ استفاده از `<stdint.h>` و `<stdbool.h>` | `int raw; int flag = 1;` | `uint16_t raw; bool isReady = true;` |
| **۴. نگهداری‌پذیری (`Maintainability`)** | تغییر ثابت‌ها از یک نقطه به‌جای گشتن در کل فایل‌ها | تکرار `1023` در چند خط مختلف | `#define ADC_MAX_COUNTS 1023U` |
| **۵. قابلیت اطمینان (`Reliability`)** | بررسی ورودی‌های نامعتبر و جلوگیری از سرریز قبل از محاسبه | ضرب و تقسیم مستقیم روی ورودی خام | چک `rawAdc <= ADC_MAX_COUNTS` پیش از تبدیل |
| **۶. مقیاس‌پذیری (`Scalability`)** | طراحی تایپ‌ها متناسب با رشد داده‌ها در طول زمان | شمارنده زمان با `uint8_t` | انتخاب `uint32_t` برای محاسبه انرژی و زمان |
| **۷. انعطاف‌پذیری (`Flexibility`)** | پارامتریک نوشتن توابع به‌جای قفل کردن به یک مقدار ثابت | `bool check75(int16_t t)` | `bool isOverTemperature(int16_t tempC, int16_t limitC)` |
| **۸. استفاده مجدد (`Reusability`)** | مستقل بودن منطق محاسبه از چاپ یا سخت‌افزار خاص | `printf` کردن داخل تابع تبدیل ADC | برگرداندن مقدار میلی‌ولت و چاپ در لایه بالا |

بیاید ببینیم چطور همه این ۸ تا معیار توی فایل [m01_good_code_sensor.c](./examples/m01_good_code_sensor.c) پیاده شدن:

<div dir="ltr">

```c
#define ADC_MAX_COUNTS        1023U
#define ADC_REF_MILLIVOLTS    UINT32_C(5000)
#define OVER_TEMP_THRESHOLD_C 75

bool isAdcSampleValid(uint16_t rawAdc) {
    return rawAdc <= ADC_MAX_COUNTS;
}

uint16_t convertAdcToMillivolts(uint16_t rawAdc) {
    if (!isAdcSampleValid(rawAdc)) {
        return 0U;
    }
    uint32_t scaled = ((uint32_t)rawAdc * ADC_REF_MILLIVOLTS) / ADC_MAX_COUNTS;
    return (uint16_t)scaled;
}

bool isOverTemperature(int16_t tempCelsius, int16_t limitCelsius) {
    return tempCelsius >= limitCelsius;
}
```

</div>

به دو تا نکته ریز توی همین ۱۸ خط دقت کنید:
1. ثابت `ADC_REF_MILLIVOLTS` با **`UINT32_C(5000)`** تعریف شده؛ چون روی AVR عدد `5000U` فقط ۱۶ بیتیه، اما `UINT32_C(5000)` خیالمون رو راحت می‌کنه که روی هر معماری‌ای ۳۲ بیتی بی‌علامت بمونه.
2. قبل از ضرب `rawAdc * ADC_REF_MILLIVOLTS`، خودِ `rawAdc` رو به `uint32_t` کست کردیم (`512 * 5000 = 2,560,000`) و بعد از تقسیم بر `1023U` (که جوابش همیشه بین `0` تا `5000` هست) خیلی امن با `(uint16_t)scaled` برش می‌گردونیم.

خروجی واقعی همین مثال:

<!-- OUTPUT_START:m01_good_code_sensor -->
<div dir="ltr">

```text
ADC raw=512 -> 2502 mV
Temp=78 C, Alarm=ACTIVE
```

</div>
<!-- OUTPUT_END:m01_good_code_sensor -->

---

## دام‌هایی که ممکنه غافلگیرتون کنن

> [!WARNING]
> 1. **کست دیرهنگام `(int32_t)(a * b)`:** اگر `a` و `b` از نوع `int16_t` باشند، روی AVR ضرب **ابتدا** در ۱۶ بیت انجام می‌شود و سرریز می‌کند، و بعد نتیجه خراب به ۳۲ بیت تبدیل می‌شود! همیشه قبل از ضرب کست کنید: `(int32_t)a * (int32_t)b`.
> 2. **پسوندهای `U` و `UINT32_C(...)` در ثابت‌ها:** عدد `5000` بدون پسوند در AVR از نوع `int` ۱۶ بیتی است؛ برای مقادیر ۱۶ بیتی بی‌علامت از `U` و برای مقادیر ۳۲ بیتی از `UINT32_C(...)` یا `UL` استفاده کنید.
> 3. **توابع بدون `(void)`:** در C نوشتن `int main()` یعنی «تعداد آرگومان‌ها مشخص نیست»؛ همیشه صریحاً `int main(void)` بنویسید.
> 4. **فرمت اشتباه در `printf`:** برای `sizeof` فقط `%zu` (نه `%d` یا `%lu`) و برای `<stdint.h>` فقط ماکروهای `<inttypes.h>` (مثل `PRIu16` و `PRId32`) مجاز است.

---

## تمرین‌ها

> تمام تمرین‌ها باید با فلگ‌های `-std=c11 -Wall -Wextra -Werror -Wconversion -pedantic` بدون هیچ هشداری کامپایل شوند.

### تمرین ۱ (مقدماتی - بارم ۲): بررسی ولتاژ تغذیه ایمن

تابعی بنویسید که بررسی کند آیا ولتاژ ورودی (بر حسب میلی‌ولت) در بازه ایمن `3000U` تا `5500U` میلی‌ولت قرار دارد یا خیر:

<div dir="ltr">

```c
bool isSupplyVoltageSafe(uint16_t millivolts);
```

</div>

- **شرایط مرزی:** مقادیر دقیقاً `3000U` و `5500U` باید `true` برگردانند؛ مقادیر خارج از بازه (`0U`، `2999U`، `5501U`، `UINT16_MAX`) باید `false` برگردانند.
- **تست پیشنهادی (`assert`):** `isSupplyVoltageSafe(3000U) == true`، `isSupplyVoltageSafe(5500U) == true`، `isSupplyVoltageSafe(2999U) == false`.

### تمرین ۲ (مقدماتی - بارم ۳): محدودسازی امن درصد (`Clamp`)

تابعی بنویسید که یک عدد علامت‌دار ۱۶ بیتی (`rawPercent`) را به بازه `0U` تا `100U` محدود کرده و با نوع `uint8_t` برگرداند:

<div dir="ltr">

```c
uint8_t clampPercentage(int16_t rawPercent);
```

</div>

- **شرایط مرزی:** مقادیر منفی (مانند `-1` و `INT16_MIN` یعنی `-32768`) باید `0U` و مقادیر بالای ۱۰۰ (مانند `101` و `INT16_MAX` یعنی `32767`) باید `100U` برگردانند، بدون هیچ هشدار `-Wconversion`.
- **تست پیشنهادی:** `clampPercentage(-32768) == 0U`، `clampPercentage(42) == 42U`، `clampPercentage(32767) == 100U`.

### تمرین ۳ (متوسط - بارم ۴): ضرب امن بدون سرریز ۱۶ بیتی

تابعی بنویسید که دو عدد `int16_t` را بدون سرریز (حتی روی معماری ۱۶ بیتی AVR) ضرب کند و حاصل دقیق را در `int32_t` برگرداند:

<div dir="ltr">

```c
int32_t computeSafeProduct(int16_t factorA, int16_t factorB);
```

</div>

- **شرایط مرزی:** هر دو ورودی باید پیش از ضرب به `(int32_t)` تبدیل شوند. برای `factorA = -32768` و `factorB = -32768` حاصل باید دقیقاً `1073741824` (معادل `INT32_C(1073741824)`) باشد.
- **تست پیشنهادی:** `computeSafeProduct(5000, 250) == 1250000`، `computeSafeProduct(-32768, -32768) == 1073741824`.

### تمرین ۴ (پیشرفته - بارم ۵): تبدیل دما و تشخیص خطای سنسور ADC

یک سنسور دما (مشابه TMP36) ولتاژ `0` تا `5000` میلی‌ولت را روی یک مبدل ADC ده بیتی (`0` تا `1023`) گزارش می‌دهد (`10 mV/°C` با آفست `500 mV` برای صفر درجه سانتی‌گراد؛ یعنی $T = \frac{V_{mV} - 500}{10}$).
1. ثابت‌های زیر را دقیقاً با `#define` تعریف کنید:
   - `ADC_MAX_COUNTS` برابر `1023U`
   - `ADC_REF_MV` برابر `UINT32_C(5000)`
   - `TEMP_ERROR_CODE` برابر `INT16_MIN`
2. تابع زیر را طوری بنویسید که اگر `rawAdc > ADC_MAX_COUNTS` بود مقدار `TEMP_ERROR_CODE` برگرداند، و در غیر این صورت ولتاژ را بدون سرریز (`uint32_t`) محاسبه کرده و دمای صحیح بر حسب درجه سانتی‌گراد (از `-50°C` تا حدود `+450°C`) را برگرداند:

<div dir="ltr">

```c
int16_t convertAdcToCelsius(uint16_t rawAdc);
```

</div>

- **شرایط مرزی و تست پیشنهادی:** برای `1024U` مقدار `INT16_MIN`، برای `0U` مقدار `-50`، برای `154U` (حدود `752 mV`) مقدار `25` و برای `1023U` (`5000 mV`) مقدار `450` برگردانده شود.

---

## چک‌لیست مرور پیش از رفتن به ماژول بعد

- [ ] می‌دانم چرا `30000 + 5000` روی ۱۶ بیت علامت‌دار به `-30536` تبدیل می‌شود و چرا کست به `int32_t` باید **قبل** از ضرب انجام شود.
- [ ] به جای `int` و `long` خام برای مقادیر حساس به محدوده از `<stdint.h>` و `<stdbool.h>` استفاده کرده‌ام.
- [ ] توابع بدون پارامتر دارای `(void)` هستند.
- [ ] چاپ `sizeof` با `%zu` و چاپ انواع `<stdint.h>` با `<inttypes.h>` انجام شده است.
- [ ] کد با `-std=c11 -Wall -Wextra -Werror -Wconversion -pedantic` بدون هشدار بیلد می‌شود.

</div>
