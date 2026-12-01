<div dir="rtl">

# ماژول ۰۷: ماژولارسازی، `static inline`، کلاس‌های حافظه، ماتریس `const`/`volatile` و `PROGMEM`

## دو خطای کلافه‌کننده سر میز کار: خطای Linker و غیب‌شدن حلقه زیر `-Os`

همین که پروژه از یه فایل `.c` بزرگ‌تر میشه و کم‌کم داریم به رجیسترهای واقعی میکروکنترلر نزدیک میشیم، دو تا اتفاق عجیب میفته که خیلی‌ها رو ساعت‌ها گیر می‌ندازه:

1. **خطای عجیب Linker (`multiple definition of ...`):** توی یه فایل هدر `config.h` نوشتید `uint32_t counter = 0;` و دو تا فایل `driver.c` و `main.c` هر دو `#include "config.h"` کردن. هر فایل جداگانه تر و تمیز کامپایل میشه، اما موقع ساخت فایل نهایی یهو Linker داد می‌زنه که `counter` دوبار تعریف شده!
2. **کدی که با `-O0` کار می‌کنه و با `-Os` قفل میشه:** توی AVR یا STM32 کد رلیز رو با بهینه‌ساز (`-Os` یا `-O2`) کامپایل می‌کنید و این تابع انتظارِ بیت رو می‌نویسید:

<div dir="ltr">

```c
void waitBroken(uint8_t *statusReg) {
    while ((*statusReg & 0x01U) == 0U) {
        /* منتظر می‌مونیم تا سخت‌افزار بیت صفر رو 1 کنه */
    }
}
```

</div>

بهینه‌ساز کامپایلر کد رو نگاه می‌کنه و پیش خودش میگه: «توی این حلقه که هیچ‌کس `*statusReg` رو عوض نمی‌کنه؛ پس اگه بار اول صفر بود، تا ابد صفر می‌مونه!» بنابراین فقط **یه بار** قبل از حلقه می‌خوندش و اگه صفر بود، برنامه رو می‌فرسته توی یه حلقه بی‌نهایت — حتی اگه سخت‌افزار یه میکروثانیه بعد اون بیت رو `1` کرده باشه!

بیاید دقیقا همون ابزارهایی که این دو تا دردسر و مدیریت حافظه ماژول‌ها رو حل می‌کنن یاد بگیریم.

---

## ۱. فرآیند کامپایل، پیش‌پردازنده (`#ifndef`) و مرز `Declaration` با `Definition`

ساخت یه برنامه چندفایلی C سه تا مرحله داره:
1. **Preprocessor:** دستورات `#include` (کپی متنی هدر) و `#define` (جایگزینی ماکرو) رو انجام میده.
2. **Compiler:** هر فایل `.c` رو جداگونه تبدیل می‌کنه به یه فایل `.o` (Object File).
3. **Linker:** همه `.o`ها رو می‌چسبونه به هم و آدرس توابع و متغیرهای مشترک رو وصل می‌کنه.

### نگهبان هدر (`Header Guard`) و قانون طلایی `.h` در برابر `.c`
اگه `a.h` و `b.h` هر دو `types.h` رو `#include` کنن، فایل `main.c` متن `types.h` رو **دوبار** می‌بینه و کامپایلر خطای `redefinition of typedef` میده. **Header Guard** جلوی این تکرار متنی رو می‌گیره:

<div dir="ltr">

```c
#ifndef BIT_MACROS_H
#define BIT_MACROS_H
/* محتوای هدر فقط یک بار در هر فایل .c پردازش میشه */
#endif /* BIT_MACROS_H */
```

</div>

> **چرا تعریف متغیر داخل `.h` ممنوعه؟**
> حواستون باشه Header Guard فقط جلوی تکرار توی **یه** فایل `.c` رو می‌گیره! اگه `uint8_t x = 0;` داخل `.h` باشه و دو تا فایل `.c` اینکلودش کنن، هر دو `.o` یه کپی مجزا از `x` می‌سازن و Linker با `multiple definition` منفجر میشه. توی `.h` فقط **اعلان (`Declaration`)** بذارید (`extern` و پروتوتایپ توابع) و **تعریف (`Definition`)** رو ببرید توی یک فایل `.c`.

---

## ۲. ماکروهای ایمن (`do-while(0)`), `static inline` و `_Static_assert`

### الف) چرا ماکروی چنددستوری بدون `do { ... } while (0)` دستور `if/else` رو می‌شکنه؟
فرض کنید یه ماکرو برای روشن‌کردن بیت و شمردن عملیات نوشتید:

<div dir="ltr">

```c
/* نسخه شکسته: */
#define REG_SET_BROKEN(reg, bit, ops) (reg) |= (uint8_t)(1U << (bit)); (ops)++;

if (isReady)
    REG_SET_BROKEN(PORTB, 5U, opsCount);
else
    handleError();
```

</div>

بعد از جایگزینی Preprocessor، کدتون عملاً این شکلی میشه:

<div dir="ltr">

```c
if (isReady)
    (PORTB) |= (uint8_t)(1U << (5U));
(opsCount)++;   /* از if افتاد بیرون و روی else خطای syntax داد! */
else
    handleError();
```

</div>

اگه دستورات رو بپیچید توی `do { ... } while (0)` (دقت کنید: بدون `;` آخرِ `while (0)`!)، کل ماکرو دقیقاً مثل یه دستور واحد با `;` خود فراخواننده کار می‌کنه ([bit_macros.h](./examples/bit_macros.h)):

<div dir="ltr">

```c
#define REG_SET_AND_COUNT(reg, bit, opsCounter) \
    do {                                        \
        (reg) |= BIT_MASK(bit);                 \
        (opsCounter)++;                         \
    } while (0)
```

</div>

### ب) تله ارزیابی دوگانه (`Double Evaluation`) و برتری `static inline`
هر جا قراره تابعی روی تایپ مشخص کار کنه، سمت ماکروی تابعی نرید! ببینید با `#define MAX(a, b) ((a) > (b) ? (a) : (b))` چه فاجعه‌ای پیش میاد:

<div dir="ltr">

```c
int32_t x = 5, y = 10;
int32_t m = MAX(x++, y++);
/* تبدیل میشه به: ((x++) > (y++) ? (x++) : (y++))  --> y دوبار زیاد شد (12)! */
```

</div>

راه‌حل تمیز C11 استفاده از **`static inline`** هست: کامپایلر تایپ ورودی و خروجی رو چک می‌کنه، آرگومان‌ها فقط **یه بار** ارزیابی میشن، و کد تابع مستقیم سر جاش باز میشه (بدون هزینه فراخوانی تابع):

<div dir="ltr">

```c
static inline int32_t maxInt32(int32_t a, int32_t b) {
    return (a > b) ? a : b;
}
```

</div>

### ج) نگهبان زمان کامپایل (`_Static_assert` توی C11)
اگه سایز یه ساختار سخت‌افزاری باید دقیقاً `4` بایت باشه، `_Static_assert` همون لحظه بیلد مچتون رو می‌گیره تا باگ وارد برد نشه:

<div dir="ltr">

```c
_Static_assert(sizeof(GpioDescriptor) == 4U, "GpioDescriptor must be exactly 4 bytes");
```

</div>

---

## ۳. کلاس‌های حافظه (`static`، `extern`، `auto`، `register`)

این کلمه‌های کلیدی دو تا چیز رو مشخص می‌کنن: **کجا دیده بشن (`Linkage`)** و **تا کِی توی RAM زنده بمونن (`Lifetime`)**. توی فایل‌های [counter_module.h](./examples/counter_module.h) و [counter_module.c](./examples/counter_module.c) هر سه تا کاربرد حیاتی رو کنار هم می‌بینید:

<div dir="ltr">

```c
/* counter_module.h */
extern const uint8_t MODULE_VERSION_MAJOR; /* فقط اعلان: حافظه‌ای ساخته نمیشه */
void counterIncrement(void);
uint32_t nextSequenceId(void);
```

</div>

<div dir="ltr">

```c
/* counter_module.c */
const uint8_t MODULE_VERSION_MAJOR = 1U;   /* تعریف یکتا برای extern */

/* ۱) static در سطح فایل: مخفی از تمام فایل‌های .c دیگه (کپسوله‌سازی + صفر برخورد Linker) */
static uint32_t internalCounter = 0U;

static uint32_t clampStep(uint32_t val) {  /* تابع خصوصی فقط توی همین فایل */
    return val + 1U;
}

uint32_t nextSequenceId(void) {
    /* ۲) static توی تابع: فقط یه بار مقدار می‌گیره و بین صدا زدن‌ها زنده می‌مونه (.data/.bss) */
    static uint32_t seqId = 100U;
    seqId++;
    return seqId;
}
```

</div>

| کلیدواژه | محل نوشتن | محل ذخیره و رفتار دقیق |
|---|---|---|
| **`static` (سطح فایل)** | متغیر سراسری یا تابع در `.c` | پیوند داخلی (`Internal Linkage`)؛ هیچ فایل دیگه‌ای حتی با `extern` بهش دسترسی نداره. پایه کپسوله‌سازی ماژول‌ها و کتابخانه‌های ماژول ۱۰ همینه! |
| **`static` (داخل تابع)** | متغیر محلی | توی `.data`/`.bss` ذخیره میشه (نه Stack!)؛ مقدارش بین تماس‌های متوالی تابع حفظ میشه، ولی فقط همون تابع می‌تونه ببینتش. |
| **`extern`** | فایل `.h` | به بقیه فایل‌ها خبر میده که این متغیر توی یه فایل `.c` تعریف شده و Linker باید آدرسش رو پیدا کنه. |
| **`auto` و `register`** | تاریخی / منسوخ | `auto` پیش‌فرض متغیرهای محلی Stack هست؛ `register` توی کامپایلرهای مدرن نادیده گرفته میشه و نمیشه `&` گرفت. |

---

## ۴. ماتریس ۴تایی `const` و `volatile` با اشاره‌گرها

کلمه کلیدی **`volatile`** به کامپایلر دستور میده: **«مقدار این خونه حافظه ممکنه بیرون از جریان عادی کد (توسط سخت‌افزار، رجیستر I/O، وقفه `ISR` یا `DMA`) عوض بشه؛ پس هیچ‌وقت توی رجیستر CPU کشش نکن و هر بار مستقیم از حافظه بخونش!»**

یه سوال همیشگی توی مصاحبه‌ها و کدهای رجیستری اینه که جایِ `const` و `volatile` نسبت به `*` چه فرقی داره؟ قاعده طلایی خوندنش اینه که **از راست به چپ** بخونید:

<div dir="ltr">

```text
Declaration                    | Pointer mutable? | Target mutable?       | Typical Embedded Use
-------------------------------+------------------+-----------------------+-----------------------------------
const uint8_t *p               | Yes              | No (read-only)        | Reading Flash table / RX buffer
uint8_t * const p              | No (fixed addr)  | Yes                   | Fixed hardware/DMA buffer pointer
volatile uint8_t *p            | Yes              | Yes (re-read always)  | R/W MMIO register (PORTB, ODR)
const volatile uint8_t *p      | Yes              | No by CPU (HW writes) | Read-only status reg (PIND, UCSR0A)
```

</div>

حالا ترکیب چهارم (`const volatile uint8_t *statusReg`) رو ببینید: کدِ ما حق نداره توی رجیستر وضعیت سخت‌افزار بنویسه (`const`)، اما سخت‌افزار هر لحظه ممکنه تغییرش بده (`volatile`). پس این حلقه اصلاح‌شده زیر `-Os` هیچ‌وقت حذف نمیشه:

<div dir="ltr">

```c
void waitCorrect(const volatile uint8_t *statusReg) {
    while ((*statusReg & 0x01U) == 0U) {
        /* توی هر دور حلقه، CPU مجبوره واقعاً از آدرس سخت‌افزار بخونه */
    }
}
```

</div>

#### مقایسه زنده اسمبلی `volatile` زیر `-Os` روی Godbolt
حتماً توی لینک پایین ببینید که کامپایلر برای `waitBroken` (که تبدیل میشه به یه حلقه بی‌نهایت!) و `waitCorrect` (که واقعاً رجیستر رو هر بار می‌خونه) چه کد اسمبلی‌ای تولید می‌کنه:
- [مقایسه زنده `volatile` در Godbolt (x86-64 vs AVR `-Os`)](https://godbolt.org/clientstate/eyJzZXNzaW9ucyI6W3siaWQiOjEsImxhbmd1YWdlIjoiYyIsInNvdXJjZSI6IiNpbmNsdWRlIDxzdGRpbnQuaD5cblxuLyogV2l0aG91dCB2b2xhdGlsZTogdW5kZXIgLU9zLCBjb21waWxlciBjYWNoZXMgKnJlZyBvbmNlIGFuZCBsb29wcyBmb3JldmVyISAqL1xudm9pZCB3YWl0QnJva2VuKHVpbnQ4X3QgKnN0YXR1c1JlZykge1xuICAgIHdoaWxlICgoKnN0YXR1c1JlZyAmIDB4MDFVKSA9PSAwVSkge1xuICAgIH1cbn1cblxuLyogV2l0aCB2b2xhdGlsZTogdW5kZXIgLU9zLCBjb21waWxlciByZS1yZWFkcyAqc3RhdHVzUmVnIG9uIGV2ZXJ5IGl0ZXJhdGlvbiAqL1xudm9pZCB3YWl0Q29ycmVjdChjb25zdCB2b2xhdGlsZSB1aW50OF90ICpzdGF0dXNSZWcpIHtcbiAgICB3aGlsZSAoKCpzdGF0dXNSZWcgJiAweDAxVSkgPT0gMFUpIHtcbiAgICB9XG59XG4iLCJjb21waWxlcnMiOlt7ImlkIjoiY2cxNDIiLCJvcHRpb25zIjoiLXN0ZD1jMTEgLU9zIC1XYWxsIC1XZXh0cmEifSx7ImlkIjoiY2F2cmcxNDIwIiwib3B0aW9ucyI6Ii1tbWN1PWF0bWVnYTMyOHAgLXN0ZD1jMTEgLU9zIC1XYWxsIC1XZXh0cmEifV19XX0)

---

## ۵. مدیریت حافظه ثابت: `PROGMEM` روی AVR در برابر `const` توی STM32

توی ماژول ۰۲ قول دادیم بگیم چطور جلوی پرشدن RAM دو کیلوبایتی AVR رو بگیریم! توی AVR اگه بنویسید:

<div dir="ltr">

```c
const char banner[] = "SYSTEM READY"; /* روی AVR موقع Boot کپی میشه توی SRAM! */
```

</div>

چون `const char *` روی AVR به‌طور پیش‌فرض آدرس SRAM رو می‌خونه، کامپایلر مجبور میشه این رشته رو از Flash کپی کنه توی SRAM! راه‌حل توی AVR ([avr/avr_main.c](./avr/avr_main.c)) استفاده از `<avr/pgmspace.h>`، صفت **`PROGMEM`** و خوندن با `pgm_read_byte` هست:

<div dir="ltr">

```c
#include <avr/pgmspace.h>

static const char flashBanner[] PROGMEM = "FLASH";
char ch = (char)pgm_read_byte(&flashBanner[0]); /* خوندن مستقیم از Flash با صفر بایت SRAM! */
```

</div>

> [!NOTE]
> **نکته معماری ARM Cortex-M / STM32:** توی STM32 چون Flash (`0x0800_0000`) و SRAM (`0x2000_0000`) هر دو توی یه فضای آدرس واحد ۴ گیگابایتی هستن، خودِ کلمه **`const`** کافیه! لینکِر STM32 داده‌های `const` رو مستقیم می‌ذاره توی بخش `.rodata` داخل **Flash** و حتی یه بایت SRAM مصرف نمی‌کنه؛ پس هیچ نیازی به `PROGMEM` یا `pgm_read_byte` ندارید!

خروجی واقعی مثال [m07_modular_and_qualifiers.c](./examples/m07_modular_and_qualifiers.c) روی Host:

<!-- OUTPUT_START:m07_modular_and_qualifiers -->
<div dir="ltr">

```text
Module v1: simPortB=0x20, opsCount=1
const volatile status snapshot: 0x05
static inline max=15 (probeA=11, probeB=15)
Module static counter=2, seq1=102, seq2=101
```

</div>
<!-- OUTPUT_END:m07_modular_and_qualifiers -->

خروجی شبیه‌سازی‌شده نسخه AVR ([avr/avr_main.c](./avr/avr_main.c)) روی `ATmega328P` (`simavr` / UART):

<!-- OUTPUT_START:avr_m07_qualifiers -->
<div dir="ltr">

```text
AVR Qualifiers v1: PORTB=0x20 ops=2 cnt=1 flash=F
```

</div>
<!-- OUTPUT_END:avr_m07_qualifiers -->

---

## اشتباهاتی که باید مراقبشان باشید

> [!CAUTION]
> 1. **تعریف متغیر یا بدنه تابع غیر-`inline` داخل فایل `.h`:** باعث خطای `multiple definition` در مرحله Link می‌شود.
> 2. **ارزیابی دوگانه در ماکروهای تابعی:** همیشه به جای `#define MAX(a,b)` از `static inline` استفاده کنید.
> 3. **جابه‌جایی جای `volatile` با `*`:** `volatile uint8_t *p` یعنی «محتوای رجیستر تغییر می‌کند» (صحیح)؛ اما `uint8_t * volatile p` یعنی «خودِ آدرسِ داخل `p` ممکن است تغییر کند» (برای رجیستر ثابت غلط است).
> 4. **گرفتن آدرس `flashBanner` با پوینتر معمولی روی AVR:** خواندن مستقیم `*flashBanner` روی AVR به آدرس اشتباهی در SRAM می‌رود؛ باید از `pgm_read_byte()` استفاده شود.

---

## تمرین‌ها

### تمرین ۱ (مقدماتی - بارم ۲): تکمیل ماکروهای بیتی ایمن (`bit_macros.h`)
ماکروهای `REG_SET_BIT(reg, bit)`، `REG_CLEAR_BIT(reg, bit)`، `REG_TOGGLE_BIT(reg, bit)` (هر سه پیچیده در `do { ... } while (0)`) و `REG_READ_BIT(reg, bit)` (بازگرداندن `1U` یا `0U`) را کامل کنید.
- **شرایط مرزی:** تست درون `if (cond) REG_TOGGLE_BIT(r, 2U); else REG_CLEAR_BIT(r, 2U);` بدون آکولاد و بدون هشدار `-Wconversion`.

### تمرین ۲ (متوسط - بارم ۴): ماژول کپسوله‌شده Ring Buffer (`ring_buf.h` / `ring_buf.c`)
یک بافر حلقوی `16` بایتی (`#define RING_BUF_CAPACITY 16U`) بسازید که آرایه و اندیس‌های `head`، `tail` و `count` آن با `static` کاملاً داخل `.c` مخفی باشند و رابط زیر را پیاده‌سازی کنید:
<div dir="ltr">

```c
void ringInit(void);
bool ringPush(uint8_t byte);
bool ringPop(uint8_t *outByte);
size_t ringCount(void);
```

</div>
- **شرایط مرزی:** در زمان پر بودن بافر (`count == 16U`) تابع `ringPush` باید `false` برگرداند و قدیمی‌ها را خراب نکند؛ در زمان خالی بودن (`count == 0U`) یا `outByte == NULL` تابع `ringPop` باید `false` برگرداند.

### تمرین ۳ (متوسط - بارم ۴): انتظار روی بیت سخت‌افزار با Timeout (`waitBitWithTimeout`)
تابعی بنویسید که بدون قفل شدن ابدی، نهایتاً تا `maxSpins` بار بیت `bit` را از رجیستر `const volatile uint8_t *reg` بررسی کند:
<div dir="ltr">

```c
bool waitBitWithTimeout(const volatile uint8_t *reg, uint8_t bit, uint32_t maxSpins);
```

</div>
- **شرایط مرزی:** اگر `reg == NULL || bit >= 8U` بود `false`. حتی اگر `maxSpins == 0U` بود یا پس از `maxSpins` بار چک‌کردن بیت هنوز `0` مانده بود `false` برگرداند؛ به محض مشاهده `1` بودن بیت، `true`.

### تمرین ۴ (پیشرفته - بارم ۵): الگوی Singleton بدون `malloc` (`system_config.h` / `.c`)
در فایل `system_config.c` یک نمونه `static SystemConfig` مخفی نگهداری کنید و توابع دسترسی زیر را بسازید:
<div dir="ltr">

```c
typedef struct {
    uint32_t baudRate;
    uint16_t timerPeriodMs;
    uint8_t nodeId;
    bool initialized;
} SystemConfig;

SystemConfig *getSystemConfig(void);
void resetSystemConfig(void);
```

</div>
- **شرایط مرزی:** در اولین فراخوانی `getSystemConfig()` اگر `initialized == false` بود، مقادیر پیش‌فرض (مثلاً `baudRate = 9600U` یا `115200U`, `timerPeriodMs = 1U`, `nodeId = 1U`, `initialized = true`) تنظیم شوند و در تماس‌های بعدی همان آدرس واحد برگردد؛ و `resetSystemConfig()` مقادیر را به حالت اولیه برگرداند.

### تمرین ۵ (مقدماتی - بارم ۳): اعتبارسنجی چیدمان فریم با `_Static_assert` و `static inline`
ساختار ۴ بایتی زیر و تابع `clampU16` را (بدون ارزیابی دوگانه روی آرگومان‌های `++`) پیاده‌سازی کنید:
<div dir="ltr">

```c
typedef struct {
    uint16_t preamble;
    uint8_t commandId;
    uint8_t payloadLen;
} UartFrameHeader;

_Static_assert(sizeof(UartFrameHeader) == 4U, "UartFrameHeader must have zero padding (4 bytes)");

static inline uint16_t clampU16(uint16_t val, uint16_t minVal, uint16_t maxVal);
```

</div>
- **شرایط مرزی:** تست `clampU16(x++, 10U, 20U)` که فقط یک‌بار `x` را افزایش دهد؛ پشتیبانی صحیح اگر `val < minVal` یا `val > maxVal`.

---

## چک‌لیست مرور پیش از رفتن به ماژول بعد

- [ ] تمام فایل‌های `.h` دارای Header Guard هستند و هیچ متغیری در آن‌ها تعریف (Definition) نشده است.
- [ ] تفاوت پیوند داخلی `static`، ماندگاری `static` محلی و اعلان `extern` را دقیق می‌دانم.
- [ ] به جای ماکروهای تابعی خطرناک از `static inline` و برای ماکروهای چندخطی از `do { ... } while (0)` استفاده می‌کنم.
- [ ] ماتریس ۴تایی `const`/`volatile` و تفاوت `PROGMEM` (AVR) با `const` (STM32) برایم کاملاً شفاف است.

</div>
