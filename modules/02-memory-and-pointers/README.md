<div dir="rtl">

# ماژول ۰۲: نقشه حافظه، متغیرها پشت صحنه و ورود به پوینترها

## وقتی کدتون کامپایل میشه: سرنوشت یک متغیر از خط اول تا اجرای CPU

تا حالا از خودتون پرسیدید وقتی می‌نویسید `int32_t sensorGain = 15;` دقیقاً چه چیزی داخل فایل باینری نهایی می‌مونه و پردازنده چطور پیداش می‌کنه؟ توی دنیای C هر متغیری که تعریف می‌کنیم ۶ تا مولفه داره که بعضی‌هاش موقع کدنویسی و کامپایل (`Compile-Time`) لازمه و بعضی‌هاش فقط وقتی برنامه روی پردازنده اجرا میشه (`Run-Time`) به کار میاد:

| مولفه | زمان حیات | پشت صحنه چه خبره؟ |
|---|---|---|
| **۱. اسم (`Name`)** | فقط `Compile-Time` | اسمی مثل `sensorGain` فقط برای خودمون و کامپایلره؛ توی فایل باینری نهایی اصلاً اسمی نمی‌مونه و همه‌چیز تبدیل به آدرس عددی میشه. |
| **۲. نوع داده (`Type`)** | `Compile-Time` | به کامپایلر میگه بایت‌های این خونه قراره چه مدلی تفسیر بشن (علامت‌دار یا بی‌علامت، صحیح یا اعشاری) و چه دستوراتی براش بسازه. |
| **۳. سایز (`Size`)** | `Compile-Time` (معمولاً) | مشخص می‌کنه متغیر چند بایت متوالی از حافظه رو می‌گیره (مثلاً `uint8_t` یک بایت و `int32_t` چهار بایت). |
| **۴. محدوده (`Range`)** | از روی نوع و سایز | سقف و کف اعدادی که توی این ظرف جا میشن رو تعیین می‌کنه (همون که توی ماژول ۰۱ دیدیم اگه ازش رد بشیم Overflow رخ میده). |
| **۵. مقدار (`Value`)** | `Run-Time` | بیت‌های واقعی‌ای که لحظه اجرای برنامه توی اون خونه‌های حافظه نشستن و می‌تونن مدام تغییر کنن. |
| **۶. آدرس (`Address`)** | `Run-Time` | دقیقاً شماره خونه یا پلاک اون متغیر توی حافظه سیستم! |

این مورد ششم — یعنی **آدرس** — کلید ورود ما به یکی از قدرتمندترین ابزارهای Embedded C هست. اما قبل از اینکه بپریم توی سینتکس، بیاید ببینیم اصلاً کجا به بن‌بست می‌خوریم که مجبور بشیم بریم سراغ آدرس‌ها!

---

## ۱. کجا به بن‌بست می‌خوریم؟ (چرا این تابع کار نمی‌کنه؟)

فرض کنید یه متغیر `sensorGain = 15` داریم و می‌خوایم یه تابع کمکی ساده بنویسیم که مقدارش رو دو برابر کنه:

<div dir="ltr">

```c
void duplicateBroken(int32_t copyValue) {
    copyValue = copyValue * 2; /* فقط نسخه کپی داخل این تابع عوض میشه! */
}

int main(void) {
    int32_t sensorGain = 15;
    duplicateBroken(sensorGain);
    /* انتظار داریم 30 چاپ بشه، اما همچنان 15 مونده! */
}
```

</div>

وقتی این کد رو اجرا می‌کنید، می‌بینید `sensorGain` اصلاً تکون نخورده و هنوز `15` مونده! چرا؟ چون توی زبان C وقتی متغیر رو این شکلی به تابع می‌فرستید، مدل پیش‌فرض **ارسال با مقدار (`Pass by Value`)** هست:

<div dir="ltr">

```text
main() Stack Frame                 duplicateBroken() Stack Frame
+-----------------------+          +-----------------------+
| sensorGain = 15       |  copy    | copyValue = 15 -> 30  |  <-- موقع return پاک میشه!
| (addr: 0x2000_0100)   | -------> | (addr: 0x2000_00F0)   |
+-----------------------+          +-----------------------+
```

</div>

تابع `duplicateBroken` اصلاً به خونه `0x2000_0100` راه نداره؛ فقط یه کپی توی یه خونه جداگانه برای خودش ساخته و وقتی تابع تموم میشه کپی هم می‌پره! شاید بگید: «خب متغیر رو گلوبال تعریف می‌کنیم!» ولی توی پروژه‌های واقعی با ده‌ها ماژول، متغیرهای گلوبال باعث تداخل و باگ‌های وحشتناک میشن؛ با `return` هم فقط یه دونه مقدار میشه برگردوند.

پس راه تمیز اینه که به‌جای فرستادنِ «کپیِ مقدار»، **آدرس خونه اصلی (`0x2000_0100`)** رو بدیم دست تابع! اما برای اینکه با خیال راحت با آدرس‌ها کار کنیم، باید اول نقشه حافظه رو ببینیم تا بفهمیم متغیرهای ما اصلاً کجا زندگی می‌کنن.

---

## ۲. نقشه حافظه (`Memory Map`): تفاوت PC، AVR و ARM Cortex-M

وقتی برنامه کامپایل و اجرا میشه، حافظه به چند بخش جدا تقسیم میشه که هر کدوم کار خودشون رو دارن. روی کامپیوتر (معماری **Von Neumann**)، کد و داده هر دو میرن توی حافظه مجازی (RAM)؛ ولی توی میکروکنترلرهایی مثل **ATmega328P (معماری Harvard)**، حافظه برنامه (**Flash**) و حافظه داده (**SRAM**) دو دنیای کاملاً جدا از هم هستن:

<div dir="ltr">

```text
PC (Von Neumann - Virtual RAM)         AVR ATmega328P (Harvard)
+------------------------------+       +---------------------+  +---------------------+
| High Addr: Stack (grows v)   |       | Flash (32 KB)       |  | SRAM (2 KB = 2048B) |
|            Local vars        |       |  .text   (Code)     |  |  .data  (init glob) |
|            ...               |       |  .rodata (PROGMEM)  |  |  .bss   (zero glob) |
|            Heap  (grows ^)   |       +---------------------+  |  Heap   (grows ^)   |
+------------------------------+                                |  ...                |
| .bss   (zero-init globals)   |                                |  Stack  (grows v)   |
| .data  (initialized globals) |                                +---------------------+
| .rodata (const / literals)   |
| .text  (machine code)        |
+------------------------------+
```

</div>

هر بخش چه کاری می‌کنه؟
- **`.text`:** دستورات کد ماشین برنامه (توی AVR داخل Flash می‌مونه).
- **`.rodata`:** ثابت‌ها و رشته‌های متنی مثل `"SENSOR-V1"`. روی ویندوز/لینوکس این بخش فقط-خواندنیه و اگه بخواید تغییرش بدید برنامه کرش می‌کنه؛ توی AVR به‌طور پیش‌فرض موقع روشن‌شدن کپی میشه توی RAM مگر اینکه با `PROGMEM` (ماژول ۰۷) توی Flash نگهش دارید.
- **`.data`:** متغیرهای سراسری و `static` که موقع تعریف مقدار اولیه غیرصفر گرفتن (مثل `int32_t globalInitializedCounter = 100;`).
- **`.bss`:** متغیرهای سراسری و `static` که مقدار اولیه ندادید و قبل از شروع `main()` خودکار صفر میشن (مثل `int32_t globalZeroBuffer[4];`).
- **Stack:** خونه موقت متغیرهای محلی توابع و آدرس‌های بازگشت. حواستون باشه توی `ATmega328P` کل SRAM فقط **۲ کیلوبایت**ه؛ پس اگه یه آرایه بزرگ توی تابع تعریف کنید خیلی سریع Stack رو می‌کوبید توی `.bss` و همه‌چیز قاطی میشه!
- **Heap:** فضای تخصیص پویا (`malloc`/`free`) که توی میکروکنترلرها به‌خاطر محدودیت RAM و خطر Fragmentation معمولاً سمتش نمیریم.

> [!NOTE]
> **نکته معماری ARM Cortex-M / STM32:** برخلاف AVR که Flash و SRAM دو فضای جدا دارن، پردازنده‌های **ARM Cortex-M (مثل STM32)** یک **فضای آدرس یکپارچه ۴ گیگابایتی (`Flat 4 GB Address Space`)** دارن:
> - `0x0800_0000`: حافظه **Flash** (`.text` و `.rodata`)
> - `0x2000_0000`: حافظه **SRAM** (`.data`, `.bss`, `Heap`, `Stack`)
> - `0x4000_0000`: رجیسترهای سخت‌افزاری (**Peripherals / MMIO**)
>
> به لطف همین طراحی، توی STM32 تمام داده‌های `const` و رشته‌های `.rodata` **خودکار داخل Flash می‌مونن** و بدون نیاز به `PROGMEM` می‌تونید با پوینتر معمولی `const char *` بخونیدشون!

---

## ۳. پشت صحنه سخت‌افزار: CPU چطور یک آدرس رو پیدا می‌کنه؟ (`System Bus`)

شاید براتون سوال پیش بیاد خودِ پردازنده چطور سراغ یه خونه خاص توی حافظه میره؟ این ارتباط از طریق سه دسته سیم یا **Bus** انجام میشه:

<div dir="ltr">

```text
        ----+-------+-------+-------+-------+------+-------+-------+-----> Data Bus (8/16/32-bit width)
            |       |       |       |       |      |       |       |
    +-------+-------+-------+-------+-------+------+-------+-------+
    | Bit 0 | Bit 1 | Bit 2 | Bit 3 | Bit 4 | Bit5 | Bit 6 | Bit 7 |  <--- Control Bus (R/W, Clock)
    +-------+-------+-------+-------+-------+------+-------+-------+  <--- Address Bus (2^N locations)
```

</div>

- **Data Bus:** داده‌ای که قراره جابه‌جا بشه از روی این خطوط رد میشه (۸ بیت هم‌زمان توی AVR، ۳۲ بیت توی ARM Cortex-M).
- **Control Bus:** مشخص می‌کنه الان قراره بخونیم یا بنویسیم و کِی کلاک بخوره.
- **Address Bus:** شماره منحصربه‌فرد خونه هدف رو روی خطوط می‌ذاره. نکته جذاب دنیای Embedded اینه که اون آدرس می‌تونه یه خونه از **RAM** باشه، یا Flash، یا حتی مستقیماً یه **رجیستر واقعی سخت‌افزار** (که توی ماژول‌های ۰۵ و ۰۹ میریم سراغش)!

> **یه تله رایج مفهومی:** عرض `Address Bus` مشخص می‌کنه CPU به چند خونه حافظه (`2^N`) دسترسی داره، نه اینکه عرض `int` چند بایته! روی AVR باس داده ۸ بیتی و آدرس‌دهی RAM شانزده بیتی هست.

---

## ۴. راه‌حل هیجان‌انگیز: اشاره‌گر (`Pointer`) و کار با آدرس‌ها

**اشاره‌گر (`Pointer`)** خیلی ساده یعنی یه متغیر که به‌جای نگه داشتنِ یه عدد یا کاراکتر، **آدرس یک خونه از حافظه** رو توی خودش نگه می‌داره. دو تا عملگر اصلی داریم:
- با **`&`** آدرس یه متغیر رو می‌گیریم: `int32_t *ptr = &sensorGain;`
- با **`*` (Dereference)** میریم توی اون آدرس و مقدار واقعی داخل خونه رو می‌خونیم یا عوض می‌کنیم: `*ptr = (*ptr) * 2;`

حالا ببینید تابع درست توی [m02_memory_map_and_bus.c](./examples/m02_memory_map_and_bus.c) چطور نوشته میشه:

<div dir="ltr">

```c
bool duplicateByPointer(int32_t *valuePtr) {
    if (valuePtr == NULL) {
        return false; /* سپر دفاعی در برابر اشاره‌گر خالی */
    }
    *valuePtr = (*valuePtr) * 2;
    return true;
}
```

</div>

<div dir="ltr">

```text
main() Stack                       duplicateByPointer(&localStackValue)
+------------------------+         +-----------------------------------+
| localStackValue:       | <------ | valuePtr = 0x2000_0100            |
| 15  -->  30            |  *ptr   | (مستقیم روی خونه اصلی می‌نویسه!)   |
| (addr: 0x2000_0100)    |         +-----------------------------------+
+------------------------+
```

</div>

### دو تا نکته مهم موقع اندازه گرفتن و چاپ کردن آدرس‌ها
1. **سایز خودِ پوینتر روی هر معماری فرق داره:** توی AVR پوینتر فقط **۲ بایت** جا می‌گیره، توی ARM Cortex-M/STM32 **۴ بایت**، و توی ویندوز/لینوکس ۶۴ بیتی **۸ بایت** (فرقی هم نمی‌کنه به `uint8_t` اشاره کنه یا `double`!).
2. **چاپ آدرس با `%p`:** طبق استاندارد C11، فرمت `%p` فقط نوع `void *` رو قبول می‌کنه؛ پس همیشه به `(void *)` کستش کنید:
   ```c
   printf("addr=%p\n", (void *)&localStackValue);
   ```

خروجی واقعی مثال [m02_memory_map_and_bus.c](./examples/m02_memory_map_and_bus.c):

<!-- OUTPUT_START:m02_memory_map_and_bus -->
<div dir="ltr">

```text
After duplicateBroken (Pass by Value) : 15
After duplicateByPointer (Pass Addr): 30
Firmware tag (.rodata): SENSOR-V1
Global .data=100, .bss[0]=0
Element distance (lastPtr - firstPtr): 3
```

</div>
<!-- OUTPUT_END:m02_memory_map_and_bus -->

---

## ۵. حساب پوینتر (`Pointer Arithmetic`)، آرایه‌ها و رشته‌ها

### چرا `ptr + 1` فقط یک بایت جلو نمیره؟
وقتی به یه پوینتر `1` اضافه می‌کنید، کامپایلر به اندازه **`1 * sizeof(*ptr)`** آدرس رو می‌بره جلو، نه ۱ بایت:

<div dir="ltr">

```text
int32_t samples[4] = {10, 20, 30, 40};
Address:   0x1000     0x1004     0x1008     0x100C
Value:    [  10  ]   [  20  ]   [  30  ]   [  40  ]
           ^                                ^
        firstPtr                         lastPtr

firstPtr + 1       == 0x1004  (چهار بایت جلوتر، چون sizeof(int32_t) == 4)
lastPtr - firstPtr == 3       (از نوع ptrdiff_t با فرمت %td -> فاصله عنصرها، نه 12 بایت!)
```

</div>

### آرایه‌ها توی ورودی تابع (`Array Decay`) و سپرِ `const`
وقتی یه آرایه مثل `samples` رو به تابع پاس می‌دید، زبان C کل آرایه رو کپی نمی‌کنه؛ فقط **آدرس اولین خونه (`&samples[0]`)** رو میده دست تابع! به همین خاطر تابع دیگه هیچ ایده‌ای نداره که این آرایه چند تا عضو داره. پس این دو تا قانون رو همیشه یادتون باشه:
1. **همیشه `size_t size` رو کنار آرایه بفرستید** و اولِ تابع `arr == NULL` رو چک کنید.
2. **اگه تابع فقط قراره بخونه، حتماً `const` بذارید:** دقت کنید این دو تا با هم فرق دارن:
   - `const int32_t *p`: خونه‌های آرایه **فقط-خواندنی** هستن (اگه بنویسید `p[0] = 5;` کامپایلر مچتون رو می‌گیره)، اما خودِ `p` می‌تونه حرکت کنه (`p++`).
   - `int32_t * const p`: آدرس داخل `p` قفل شده و ثابت می‌مونه (معمولاً برای بافرهای ثابت سخت‌افزار)، ولی محتوای خونه‌ها قابل تغییره.

### رشته‌های C (`'\0'`) و تله `<ctype.h>`
توی C رشته همون آرایه `char` هست که یه `'\0'` آخرش داره. فقط حواستون به تفاوت حافظه‌ای این دو تا تعریف باشه:
- `char editable[] = "AVR";`: این ۴ بایت (`'A','V','R','\0'`) کپی میشه روی **Stack** و راحت می‌تونید عوضش کنید.
- `const char *tag = "SENSOR-V1";`: یه پوینتره به متنِ ثابت توی **`.rodata`**؛ اگه به زور عوضش کنید روی ویندوز کرش می‌کنه و روی AVR هم بدون `PROGMEM` جای SRAM رو تنگ می‌کنه.

و یه نکته ایمنی خیلی مهم توی پیمایش رشته‌ها: توی پلتفرم‌هایی که `char` علامت‌داره، کاراکترهای با کد بالای `127` منفی دیده میشن؛ اگه یه کاراکتر منفی (به‌جز `EOF`) رو مستقیم بدید به توابع `<ctype.h>` مثل `isalpha` یا `isdigit` رفتار تعریف‌نشده (`UB`) می‌سازه! پس همیشه اینطوری بنویسید:

<div dir="ltr">

```c
if (isalpha((unsigned char)str[i])) {
    count++;
}
```

</div>

خروجی واقعی مثال [m02_arrays_and_strings.c](./examples/m02_arrays_and_strings.c):

<!-- OUTPUT_START:m02_arrays_and_strings -->
<div dir="ltr">

```text
Sum of 5 elements: 150
Reversed: 50 40 30 20 10
Alpha count in "AVR-328P!": 4
```

</div>
<!-- OUTPUT_END:m02_arrays_and_strings -->

---

## دام‌هایی که باید مراقبشان باشید

> [!CAUTION]
> 1. **زیرریز `size_t` (`Underflow`):** تایپ `size_t` بدون علامت است. اگر در آرایه خالی بنویسید `size - 1` یا در جستجوی دودویی هنگام `mid == 0U` بنویسید `mid - 1U`، حاصل به بزرگ‌ترین عدد ممکن (`SIZE_MAX`) می‌پرد و حلقه بی‌نهایت یا خرابی حافظه می‌سازد! همیشه قبل از تفریق، صفر نبودن را چک کنید.
> 2. **برگرداندن آدرس متغیر محلی (`Dangling Pointer`):** به محض پایان تابع، خانه Stack متغیرهای محلی آزاد می‌شود؛ هرگز `&localVar` را `return` نکنید.
> 3. **استفاده از پوینتر پیش از بررسی `NULL`:** پیش از `*ptr` یا `arr[i]` همیشه `ptr == NULL` را چک کنید.
> 4. **تفریق مستقیم در مقایسه (`a - b`):** اگر `a = INT32_MIN` و `b = 1` باشد، `a - b` سرریز می‌کند؛ به جایش از `(a > b) - (a < b)` استفاده کنید.
> 5. **فرمت چاپ:** `%zu` برای `size_t`، `%td` برای `ptrdiff_t` و کست `(void *)` برای `%p`.

---

## تمرین‌ها

> تمام توابع باید ورودی‌های `NULL`، `size == 0U` و ظرفیت کم را ایمن مدیریت کنند و بدون هشدار با `-std=c11 -Wall -Wextra -Werror -Wconversion -pedantic` کامپایل شوند.

### بخش الف: تمرین‌های آرایه با اشاره‌گر (۱ تا ۲۱)

| شماره | سوال و پروتوتایپ دقیق | نکات، قرارداد خطا و شرایط مرزی | بارم |
|---|---|---|---|
| **۱** | چاپ عناصر آرایه:<br>`void printArray(const int32_t *arr, size_t size);` | اگر `arr == NULL` یا `size == 0U` بود بدون کرش پیام `[]` یا خالی چاپ کند. | ۱ |
| **۲** | مقداردهی تمام خانه‌های آرایه با یک عدد ثابت:<br>`bool fillArray(int32_t *arr, size_t size, int32_t value);` | اگر `arr == NULL` بود `false` برگرداند؛ برای `size == 0U` (با `arr != NULL`) `true`. | ۱ |
| **۳** | کپی کامل آرایه به آرایه دیگر:<br>`bool copyArray(const int32_t *src, int32_t *dest, size_t size);` | بررسی `src == NULL \|\| dest == NULL`؛ ایمن برای `size == 0U`. | ۲ |
| **۴** | کپی از موقعیت دلخواه در آرایه دوم:<br>`bool copyArrayAtOffset(const int32_t *src, size_t srcSize, int32_t *dest, size_t destCapacity, size_t destOffset);` | اگر `destOffset > destCapacity` یا `srcSize > destCapacity - destOffset` بود (بدون سرریز جمع) `false` برگرداند. | ۲ |
| **۵** | معکوس کردن آرایه درجا:<br>`bool reverseArray(int32_t *arr, size_t size);` | روی `size == 0U` و `size == 1U` بدون زیرریز `size - 1U` مقدار `true` برگرداند. | ۲ |
| **۶** | کپی معکوس به آرایه دوم:<br>`bool reverseCopyArray(const int32_t *src, int32_t *dest, size_t size);` | بررسی `NULL` و ایمن روی `size == 0U`. | ۳ |
| **۷** | پیدا کردن عدد و بازگشت آدرس خانه آن:<br>`const int32_t *findElement(const int32_t *arr, size_t size, int32_t target);` | در صورت نبودن یا `arr == NULL` مقدار `NULL` برگرداند. | ۲ |
| **۸** | مقایسه دو آرایه عضو به عضو:<br>`int compareArrays(const int32_t *a, const int32_t *b, size_t size);` | برابر `0`، اولین عضو بزرگ‌تر در `a` برابر `1` و کوچک‌تر `-1` (با `(a[i] > b[i]) - (a[i] < b[i])` بدون سرریز). | ۳ |
| **۹** | یافتن یک پترن (دنباله اعداد) درون آرایه بزرگ‌تر:<br>`const int32_t *findPattern(const int32_t *arr, size_t arrSize, const int32_t *pattern, size_t patternSize);` | اگر `patternSize == 0U` یا `patternSize > arrSize` یا هر اشاره‌گر `NULL` بود `NULL` برگرداند. | ۴ |
| **۱۰** | افزودن یک آیتم به آرایه با ظرفیت ثابت:<br>`bool insertElement(int32_t *arr, size_t *size, size_t capacity, int32_t value);` | اگر `arr == NULL \|\| size == NULL \|\| *size >= capacity` بود `false` برگرداند. | ۳ |
| **۱۱** | حذف اولین وقوع یک آیتم از آرایه:<br>`bool removeElement(int32_t *arr, size_t *size, int32_t target);` | اگر یافت نشد یا `*size == 0U` بود بدون زیرریز `false` برگرداند وگرنه عناصر بعدی را به چپ شیفت دهد. | ۳ |
| **۱۲** | جستجوی دودویی (`Binary Search`):<br>`bool binarySearch(const int32_t *arr, size_t size, int32_t target, size_t *outIndex);` | تست روی آرایه خالی (`size == 0U`) و عنصر کوچک‌تر از خانه صفر (محافظت `if (mid == 0U) break;`). | ۴ |
| **۱۳** | محاسبه میانگین عناصر آرایه:<br>`bool computeAverage(const int32_t *arr, size_t size, double *outAvg);` | جمع عناصر با `int64_t` برای جلوگیری از سرریز؛ روی `size == 0U` یا `NULL` مقدار `false`. | ۲ |
| **۱۴** | یافتن کمینه و بیشینه آرایه:<br>`bool findMinMax(const int32_t *arr, size_t size, int32_t *outMin, int32_t *outMax);` | روی `size == 0U` یا هر اشاره‌گر `NULL` مقدار `false`. | ۳ |
| **۱۵** | شمارش تعداد تکرار یک عدد:<br>`size_t countOccurrences(const int32_t *arr, size_t size, int32_t target);` | برای `arr == NULL` مقدار `0U`. | ۳ |
| **۱۶** | میانگین هر سطر در آرایه دوبعدی:<br>`bool computeRowAverages(size_t rows, const int32_t matrix[][4], double *outRowAvgs);` | ستون ثابت `MATRIX_COLS = 4U` (بدون VLA)؛ در `rows == 0U` یا `NULL` مقدار `false`. | ۴ |
| **۱۷** | بررسی پالیندروم (تقارنی) بودن آرایه:<br>`bool isPalindrome(const int32_t *arr, size_t size);` | آرایه `0` و `1` عضوی (با `arr != NULL`) مقدار `true` و `arr == NULL` مقدار `false`. | ۳ |
| **۱۸** | مرتب‌سازی صعودی یا نزولی:<br>`bool sortArray(int32_t *arr, size_t size, bool ascending);` | کنترل `size < 2U` بدون زیرریز `size - 1U`. | ۴ |
| **۱۹** | بزرگ‌ترین عنصر مشترک دو آرایه:<br>`bool findLargestCommonElement(const int32_t *a, size_t sizeA, const int32_t *b, size_t sizeB, int32_t *outCommon);` | از `bool` و `outCommon` استفاده کنید تا اعداد منفی هم درست پشتیبانی شوند. | ۴ |
| **۲۰** | حذف عناصر تکراری درجا:<br>`bool removeDuplicates(int32_t *arr, size_t *size);` | حفظ ترتیب اولیه عناصر و به‌روزرسانی `*size`؛ ایمن روی `0` و `1` عضو. | ۳ |
| **۲۱** | طولانی‌ترین زیرآرایه پیوسته با مجموع مشخص:<br>`bool findLongestSubarrayWithSum(const int32_t *arr, size_t size, int64_t targetSum, size_t *outStart, size_t *outEnd);` | جمع با `int64_t`؛ اگر وجود نداشت `false`. | ۵ |

### بخش ب: تمرین‌های رشته‌ها با `const char *` (۱ تا ۱۱)

| شماره | سوال و پروتوتایپ دقیق | نکات، قرارداد خطا و شرایط مرزی | بارم |
|---|---|---|---|
| **۱** | کپی ایمن رشته:<br>`bool safeStringCopy(char *dest, size_t destCapacity, const char *src);` | اگر `destCapacity == 0U` بود `false`؛ اگر `src` جا نشد `dest` با `'\0'` بسته شود و `false` برگرداند. | ۱ |
| **۲** | الحاق یک رشته به انتهای رشته دیگر:<br>`bool safeStringConcat(char *dest, size_t destCapacity, const char *src);` | بررسی طول فعلی `dest` در محدوده `destCapacity` و جلوگیری کامل از سرریز بافر. | ۱ |
| **۳** | مقایسه دو رشته:<br>`int compareStrings(const char *s1, const char *s2);` | مقایسه کاراکتری با کست به `(unsigned char)` و خروجی `-1`، `0`، `1`. | ۲ |
| **۴** | جستجوی کاراکتر و بازگشت آدرس آن:<br>`const char *findChar(const char *str, char target);` | کاراکتر پایان رشته `'\0'` را هم در صورت درخواست پیدا کند؛ برای `str == NULL` مقدار `NULL`. | ۲ |
| **۵** | محاسبه طول رشته:<br>`size_t stringLength(const char *str);` | برای `NULL` مقدار `0U`. | ۱ |
| **۶** | یافتن زیررشته در متن:<br>`const char *findSubstring(const char *haystack, const char *needle);` | اگر `needle` خالی (`""`) بود، خود `haystack` برگردانده شود. | ۳ |
| **۷** | مقایسه دو رشته تا حداکثر `maxLen` کاراکتر:<br>`int compareStringsN(const char *s1, const char *s2, size_t maxLen);` | برای `maxLen == 0U` مقدار `0` برگرداند. | ۲ |
| **۸** | جایگزینی تمام وقوعات زیررشته با کنترل ظرفیت:<br>`bool replaceSubstring(const char *src, const char *oldSub, const char *newSub, char *dest, size_t destCapacity);` | اگر `oldSub` خالی (`""`) یا `destCapacity` ناکافی بود `false` برگرداند. | ۴ |
| **۹** | رمزنگاری و رمزگشایی سزار (`Caesar Cipher`):<br>`bool caesarCipher(char *str, int32_t shift, bool decrypt);` | حتماً `isalpha((unsigned char)c)` و حفظ حروف بزرگ/کوچک حتی برای `shift` منفی یا بزرگ‌تر از `26`. | ۵ |
| **۱۰** | الگوریتم KMP برای یافتن تمام وقوعات الگو:<br>`size_t kmpFindAll(const char *text, const char *pattern, size_t *outIndices, size_t maxMatches);` | استفاده از آرایه `lps` با ظرفیت ثابت `MAX_KMP_PATTERN_LEN` (`64U`, بدون VLA). | ۵ |
| **۱۱** | بلندترین زیردنباله مشترک (`LCS`):<br>`bool longestCommonSubsequence(const char *s1, const char *s2, size_t *outLen);` | پیاده‌سازی با آرایه یک‌بعدی ثابت (`MAX_LCS_LEN = 64U`, بدون VLA دوبعدی)؛ اگر طول بیشتر از ظرفیت بود `false`. | ۵ |

---

## چک‌لیست مرور پیش از رفتن به ماژول بعد

- [ ] تفاوت `Compile-Time` (نام، نوع، سایز) و `Run-Time` (مقدار، آدرس) و نقشه حافظه PC، AVR (Harvard 2KB SRAM) و STM32 (Flat 4GB) را می‌دانم.
- [ ] می‌دانم `ptr + 1` بر اساس `sizeof(*ptr)` جلو می‌رود و `ptr2 - ptr1` از نوع `ptrdiff_t` است.
- [ ] تمام آرایه‌ها همراه با `size_t` و اشاره‌گرهای فقط-خواندنی با `const` ارسال و از `NULL` و زیرریز `size == 0U` محافظت شده‌اند.
- [ ] تمام `%p`ها به `(void *)` و آرگومان‌های `<ctype.h>` به `(unsigned char)` کست شده‌اند.

</div>
