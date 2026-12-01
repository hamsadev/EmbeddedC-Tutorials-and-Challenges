<div dir="rtl">

# ماژول ۰۳: اشاره‌گرهای پیشرفته (`void *`، اشاره‌گر به اشاره‌گر `**` و امنیت Casting)

## وقتی یه `*` معمولی زیر فشار پروژه کم میاره

توی ماژول ۰۲ با `int32_t *` و `const char *` خیلی راحت آرایه‌ها و رشته‌ها رو مدیریت کردیم. اما همین که پامون رو می‌ذاریم توی کدهای عمومی‌تر، بافرهای پویا و بسته‌های باینری، یهو می‌بینیم سه جا یه `*` ساده کارمون رو راه نمی‌ندازه:

1. **کپی‌کاری توابع برای تایپ‌های مختلف:** فرض کنید یه تابع تمیز `swapInt32(int32_t *a, int32_t *b)` نوشتید؛ فردا برای `uint16_t` و `double` هم دقیقاً همون منطق رو می‌خواید! بدون ابزار جنریک مجبورید سه تا تابع تکراری بنویسید.
2. **وقتی خودِ آدرس یه پوینتر باید عوض بشه:** فکر کنید `int32_t *samples = NULL;` دارید و می‌خواید یه تابع براش حافظه بگیره یا با `realloc` بزرگ‌ترش کنه. اگه `samples` رو با `int32_t *` بفرستید توی تابع، تابع فقط یه کپی از آدرس می‌گیره و `samples` توی `main` همچنان `NULL` می‌مونه!
3. **تله خواندن مستقیم بافرهای خام (`uint8_t *`):** یه بسته باینری `uint8_t rxBuf[6]` از پورت سریال رسیده و عدد ۳۲ بیتی از بایت ۱ شروع شده. اگه وسوسه بشید و بنویسید `*(uint32_t *)(rxBuf + 1)`، ممکنه روی ویندوز تصادفی کار کنه، اما روی پردازنده‌های **ARM Cortex-M0** همون لحظه **`HardFault`** میده و زیر بهینه‌ساز کامپایلر با قانون `Strict Aliasing` خراب میشه!

بیاید ببینیم زبان C برای هر سه تا دردسر چه راه‌حل شیکی گذاشته.

---

## ۱. اشاره‌گر عمومی `void *` و پیاده‌سازی جنریک بدون VLA

خیلی ساده بگم: `void *` یعنی **«آدرس یه خونه از حافظه که فعلاً روش برچسب نوع نزدیم»**. هر پوینتر داده‌ای (مثل `int32_t *` یا `double *`) بدون کست اضافه به `void *` تبدیل میشه؛ اما چون کامپایلر نمی‌دونه هر عنصر چند بایته، دو تا کار روی `void *` **ممنوعه**:
- خواندن یا نوشتن مستقیم: `*ptr` (خطای کامپایل)
- حساب پوینتر: `ptr + 1` یا `ptr++` (توی استاندارد ISO C11 `-pedantic` خطاست؛ چون گام حرکت معلوم نیست).

**خب پس چطور باهاش کار کنیم؟**
کنار `void *`، سایز هر عنصر (`size_t elemSize`) رو هم می‌گیریم و توی تابع، پوینتر رو تبدیل می‌کنیم به **`uint8_t *`** تا بایت‌به‌بایت جابه‌جاش کنیم:

<div dir="ltr">

```text
void *a ──(cast to uint8_t *)──> [ byte 0 ][ byte 1 ][ byte 2 ][ byte 3 ]
                                     ^--- حرکت دقیق 1 بایتی و کپی تکه به تکه با بافر ثابت
```

</div>

اینجا یه تله خیلی معروف هست: خیلی‌ها برای جابه‌جایی بایت‌ها می‌نویسن `uint8_t temp[elemSize];` (یه **VLA** روی Stack). اگه `elemSize` یه ساختار بزرگِ چند کیلوبایتی باشه، Stack دوکیلوبایتی AVR منفجر میشه! توی [m03_void_pointer_generic.c](./examples/m03_void_pointer_generic.c) از یه **بافر ثابت ۶۴ بایتی** و حلقه تکه‌تکه (`Chunked Swap`) استفاده کردیم:

<div dir="ltr">

```c
bool genericSwap(void *a, void *b, size_t elemSize) {
    if (a == NULL || b == NULL || elemSize == 0U) {
        return false;
    }
    if (a == b) {
        return true; /* اگه دو تا آدرس یکی باشن اصلاً نیازی به کپی نیست */
    }

    uint8_t temp[64];
    uint8_t *ptrA = (uint8_t *)a;
    uint8_t *ptrB = (uint8_t *)b;
    size_t remaining = elemSize;

    while (remaining > 0U) {
        size_t chunk = (remaining < sizeof(temp)) ? remaining : sizeof(temp);
        memcpy(temp, ptrA, chunk);
        memcpy(ptrA, ptrB, chunk);
        memcpy(ptrB, temp, chunk);
        ptrA += chunk;
        ptrB += chunk;
        remaining -= chunk;
    }
    return true;
}
```

</div>

به ظرافت خط `if (a == b) return true;` دقت کنید: وقتی خود متغیر رو با خودش جابه‌جا کنیم، اصلاً وقت تلف نمی‌کنه و سریع برمی‌گرده.

خروجی واقعی همین تابع روی `int32_t` و `double`:

<!-- OUTPUT_START:m03_void_pointer_generic -->
<div dir="ltr">

```text
Swapped int32_t: x=-250, y=100
Swapped double : a=41.25, b=23.50
```

</div>
<!-- OUTPUT_END:m03_void_pointer_generic -->

---

## ۲. اشاره‌گر به اشاره‌گر (`**`) — یه پله بالاتر!

یادتون هست توی ماژول ۰۲ گفتیم برای اینکه تابع بتونه یه `int32_t` بیرون رو عوض کنه، باید آدرسش (`int32_t *`) رو بفرستیم؟ دقیقاً با همون منطق، اگه خود متغیری که می‌خوایم تغییرش بدیم از جنس `int32_t *` باشه (مثلاً یه بافر پویا یا خروجی اشاره به یه رکورد)، تابع باید آدرسِ اون اشاره‌گر رو بگیره؛ یعنی **`int32_t **`**!

<div dir="ltr">

```text
main() Stack                             resizeIntBuffer(&samples, &capacity, 3)
+-----------------------------+          +------------------------------------+
| samples  = NULL -> 0x2080   | <------- | outBuffer = &samples (int32_t **)  |
| (addr: 0x2000_0120)         |   write  | *outBuffer = resized;              |
+-----------------------------+          +------------------------------------+
```

</div>

### الگوی طلایی ضدنشت حافظه (`Leak-Safe realloc`)
یه اشتباه خیلی رایج موقع بزرگ‌تر کردن یه آرایه پویا اینه که بنویسیم:

<div dir="ltr">

```c
/* خطرناک: اگه realloc شکست بخوره و NULL برگردونه، آدرس قبلی هم گم میشه! */
*outBuffer = (int32_t *)realloc(*outBuffer, newCapacity * sizeof(int32_t));
```

</div>

اگه حافظه پر باشه، `realloc` مقدار `NULL` برمی‌گردونه اما بلوک قبلی رو **آزاد نمی‌کنه**! با کد بالا آدرس قبلی روی `*outBuffer` بازنویسی میشه و اون تیکه حافظه تا آخر عمر برنامه بدون صاحب توی RAM می‌مونه (**Memory Leak**). روش استاندارد توی [m03_double_pointer_and_aliasing.c](./examples/m03_double_pointer_and_aliasing.c):

<div dir="ltr">

```c
bool resizeIntBuffer(int32_t **outBuffer, size_t *outCapacity, size_t newCapacity) {
    if (outBuffer == NULL || outCapacity == NULL) {
        return false;
    }
    if (newCapacity == 0U) {
        free(*outBuffer);
        *outBuffer = NULL;
        *outCapacity = 0U;
        return true;
    }
    /* پیشگیری از سرریز محاسبه بایت قبل از realloc */
    if (newCapacity > SIZE_MAX / sizeof(int32_t)) {
        return false;
    }

    int32_t *resized = (int32_t *)realloc(*outBuffer, newCapacity * sizeof(int32_t));
    if (resized == NULL) {
        return false; /* آدرس قبلی *outBuffer دست‌نخورده و سالم مونده! */
    }

    *outBuffer = resized;
    *outCapacity = newCapacity;
    return true;
}
```

</div>

### کاربرد دوم `**`: آرایه رشته‌ها (`const char *arr[]`)
توی `char table[4][16]` همه‌چیز توی یه جدول مستطیلی کنار هم چیده شده و کلی فضای خالی هدر میره؛ اما توی `const char *peripherals[4] = {"UART", "I2C", "SPI", "ADC"};` یه آرایه ۴تایی از **اشاره‌گر به رشته** داریم:

<div dir="ltr">

```text
peripherals (Array of 4 pointers on Stack)
[0] ──> "UART\0"   (in .rodata)
[1] ──> "I2C\0"    (in .rodata)
[2] ──> "SPI\0"    (in .rodata)
[3] ──> "ADC\0"    (in .rodata)
```

</div>

وقتی این آرایه رو مرتب می‌کنیم (`sortStringArray(const char **arr, size_t count, bool ascending)`), هیچ کاراکتری کپی نمیشه! فقط **خودِ اشاره‌گرهای ۴ بایتی/۸ بایتی** داخل `peripherals` جابه‌جا میشن.
> **نکته مهم `const` توی `**`:** اگه تابعی رشته‌ها رو فقط می‌خونه (مثل `findStringInArray`), باید پارامتر رو **`const char * const *arr`** بگیرید. ضمناً توی C استاندارد نمی‌تونید `char **` رو همینطوری بدید به `const char **` (کامپایلر برای حفظ امنیت نوع خطا میده).

---

## ۳. قوانین `Alignment`، `Strict Aliasing` و خواندن امن بافرهای خام

به این کد نگاه کنید؛ یکی از پرتکرارترین باگ‌ها توی پردازش بسته‌های UART/CAN همینه:

<div dir="ltr">

```c
uint8_t rawPacket[6] = {0xAAU, 0x78U, 0x56U, 0x34U, 0x12U, 0x55U};
/* تله مرگبار! */
uint32_t bad = *(const uint32_t *)&rawPacket[1];
```

</div>

چرا این یه خط هم‌زمان دو تا قانون مهم رو می‌شکنه؟
1. **نقض تراز حافظه (`Unaligned Access`):** آرایه `rawPacket` با بایت اولش (`0xAA`) روی آدرس مضرب ۴ نشسته، اما `&rawPacket[1]` میشه `base + 1` که **مضرب ۴ نیست**! روی **ARM Cortex-M0** خواندن ۳۲ بیتی از آدرس نامضرب ۴ بلافاصله پردازنده رو می‌فرسته توی **`HardFault`** (و توی **Cortex-M3/M4** در دستورات چندکلمه‌ای یا وقتی `UNALIGN_TRP` روشنه باعث `UsageFault` میشه).
2. **نقض `Strict Aliasing`:** استاندارد C11 به کامپایلر اجازه میده فرض کنه یه `uint32_t *` و یه آرایه `uint8_t` به دو تا چیز بی‌ربط اشاره دارن؛ پس بهینه‌ساز (`-O2`/`-Os`) ممکنه ترتیب پر کردن `rawPacket` و خوندن `*badPtr` رو جابه‌جا کنه و باگ عجیب بسازه!

**راه‌حل تمیز و بدون حتی یک سیکل هزینه اضافه:**

<div dir="ltr">

```c
uint32_t decoded = 0U;
memcpy(&decoded, &rawPacket[1], sizeof(decoded));
```

</div>

نگران سرعت فراخوانی `memcpy` نباشید! کامپایلرهای امروزی (`gcc` / `arm-none-eabi-gcc` / `avr-gcc`) به `memcpy` با طول ثابت `4` به چشم یه عمل درونی نگاه می‌کنن و موقع بهینه‌سازی دقیقاً سریع‌ترین دستور مجاز همون CPU رو جاش می‌ذارن.

خروجی واقعی مثال [m03_double_pointer_and_aliasing.c](./examples/m03_double_pointer_and_aliasing.c):

<!-- OUTPUT_START:m03_double_pointer_and_aliasing -->
<div dir="ltr">

```text
Buffer resized to 3: [10, 20, 30]
Sorted strings: ADC I2C SPI UART
Safe memcpy unaligned read: 0x12345678
```

</div>
<!-- OUTPUT_END:m03_double_pointer_and_aliasing -->

*(حواستون باشه: توی ماژول ۰۶ می‌بینیم اگه بافر از یه دستگاه دیگه با Endianness متفاوت بیاد، حتی `memcpy` هم به تنهایی کافی نیست و باید بریم سراغ Byte-Shift پورتابل!)*

---

## اشتباهاتی که باید مراقبشان باشید

> [!WARNING]
> 1. **حساب اشاره‌گر روی `void *`:** در C11 استاندارد (`-pedantic`) عبارت `ptr + 1` روی `void *` غیرمجاز است؛ ابتدا به `(uint8_t *)` یا `(const uint8_t *)` کست کنید.
> 2. **VLA در توابع جنریک:** نوشتن `uint8_t tmp[elemSize];` روی میکروکنترلر خطر سرریز Stack دارد؛ همیشه از بافر ثابت کوچک (`uint8_t temp[64]`) و کپی تکه‌تکه استفاده کنید.
> 3. **تبدیل ضمنی `char **` به `const char **`:** کامپایلر هشدار می‌دهد؛ امضای تابع را برای خواندن `const char * const *` و برای جابه‌جایی اشاره‌گرها `const char **` بنویسید.
> 4. **ضرب بدون کنترل سرریز در `malloc`/`realloc`:** همیشه پیش از `count * elemSize` بررسی کنید `count <= SIZE_MAX / elemSize`.
> 5. **محاسبه `bufferLen - offset` بدون چک پیشین:** اگر `offset > bufferLen` باشد، تفریق `size_t` دچار زیرریز می‌شود؛ ابتدا `offset <= bufferLen` را چک کنید.

---

## تمرین‌ها

> تمام تمرین‌ها باید بدون VLA، بدون هشدار کامپایلر و با کنترل دقیق `NULL`، `0U` و سرریز پیاده‌سازی شوند.

### تمرین ۱ (مقدماتی - بارم ۲): پر کردن و جستجوی جنریک با `void *`

دو تابع زیر را بدون VLA و با پیمایش بایتی (`uint8_t *` / `const uint8_t *` و `memcpy` یا `memcmp`) پیاده‌سازی کنید:

<div dir="ltr">

```c
bool genericFill(void *buffer, size_t count, size_t elemSize, const void *pattern);
bool genericFindIndex(const void *arr, size_t count, size_t elemSize, const void *target, size_t *outIndex);
```

</div>

- **شرایط مرزی:**
  - اگر `buffer == NULL` یا `pattern == NULL` یا `elemSize == 0U` بود `genericFill` باید `false` برگرداند (برای `count == 0U` با ورودی معتبر `true`).
  - در `genericFindIndex` اگر یافت نشد یا `arr == NULL || target == NULL || outIndex == NULL || elemSize == 0U || count == 0U` بود `false` برگرداند؛ در صورت یافتن، اندیس اولین تطابق را در `*outIndex` بنویسد و `true` برگرداند.

### تمرین ۲ (متوسط - بارم ۴): بافر پویا با `**` و `realloc` امن

توابع زیر را برای مدیریت یک آرایه پویای `int32_t` پیاده‌سازی کنید (فقط برای کدهای Host):

<div dir="ltr">

```c
bool dynamicPushBack(int32_t **outBuffer, size_t *outSize, size_t *outCapacity, int32_t value);
bool dynamicRemoveAt(int32_t *buffer, size_t *outSize, size_t index);
void dynamicFree(int32_t **outBuffer, size_t *outSize, size_t *outCapacity);
```

</div>

- **شرایط مرزی:**
  - در `dynamicPushBack`: اگر `*outCapacity == 0U` ظرفیت اولیه مثلاً `4U` (یا `1U`) شود و در زمان پرشدن دو برابر شود (با چک سرریز `SIZE_MAX / 2U` و `SIZE_MAX / sizeof(int32_t)`). در صورت شکست `realloc`، آدرس قبلی `*outBuffer` دست‌نخورده بماند و `false` برگرداند.
  - در `dynamicRemoveAt`: اگر `buffer == NULL || outSize == NULL || index >= *outSize` بود `false` برگرداند؛ وگرنه با شیفت به چپ حذف کند و `*outSize` را یکی کم کند.
  - در `dynamicFree`: اگر `outBuffer != NULL` بود `free(*outBuffer); *outBuffer = NULL;` و در صورت غیر `NULL` بودن `outSize` و `outCapacity` هر دو را صفر کند.

### تمرین ۳ (متوسط - بارم ۴): مرتب‌سازی و جستجو در آرایه رشته‌ها (`**`)

توابع زیر را بدون استفاده از `strcmp` غیرایمن در برابر `NULL` یا با مقایسه کاراکتری `(unsigned char)` بنویسید:

<div dir="ltr">

```c
bool sortStringArray(const char **arr, size_t count, bool ascending);
bool findStringInArray(const char *const *arr, size_t count, const char *target, size_t *outIndex);
bool binarySearchStrings(const char *const *arr, size_t count, const char *target, size_t *outIndex);
```

</div>

- **شرایط مرزی:** بررسی `NULL` برای آرایه، رشته‌های داخل آن، `target` و `outIndex`؛ محافظت از `mid == 0U` در `binarySearchStrings` (آرایه فرض می‌شود صعودی مرتب شده است).

### تمرین ۴ (پیشرفته - بارم ۴): یافتن اولین الگو از میان مجموعه‌ای از رشته‌ها

تابعی بنویسید که آرایه‌ای از الگوهای رشته‌ای را درون `text` جستجو کند و اولین موقعیت تطابق در متن (کمترین `offset` در `text`؛ در صورت تساوی، کوچک‌ترین اندیس الگو) را برگرداند:

<div dir="ltr">

```c
bool findFirstMatchingPattern(const char *text,
                              const char *const *patterns,
                              size_t patternCount,
                              size_t *outTextOffset,
                              size_t *outPatternIndex);
```

</div>

- **شرایط مرزی:** اگر `text == NULL || patterns == NULL || outTextOffset == NULL || outPatternIndex == NULL || patternCount == 0U` بود `false` برگرداند. الگوهای `NULL` یا خالی (`""`) در آرایه نادیده گرفته شوند و در صورت نبود تطابق `false` برگرداند.

### تمرین ۵ (پیشرفته - بارم ۴): خواندن امن عدد ۳۲ بیتی از بافر باینری

تابعی بنویسید که بدون کست مستقیم `*(const uint32_t *)`، یک عدد `uint32_t` را با `memcpy` از آفست دلخواه بافر بخواند:

<div dir="ltr">

```c
bool readUint32Safely(const uint8_t *buffer, size_t bufferLen, size_t offset, uint32_t *outValue);
```

</div>

- **شرایط مرزی:** بدون سرریز جمع (`offset + 4`)! ابتدا `buffer == NULL || outValue == NULL || offset > bufferLen` و سپس `bufferLen - offset < sizeof(uint32_t)` را چک کند و در صورت نامعتبر بودن `false` برگرداند.

---

## چک‌لیست مرور پیش از رفتن به ماژول بعد

- [ ] هیچ `void *` را بدون کست به `uint8_t *` جابه‌جا نکرده‌ام و از VLA پرهیز کرده‌ام.
- [ ] هیچ بافر باینری را مستقیماً به `uint16_t *` یا `uint32_t *` کست نکرده‌ام (فقط `memcpy` یا خواندن بایتی).
- [ ] در `realloc` همیشه از متغیر کمکی `resized` استفاده کرده‌ام تا هنگام شکست، حافظه قبلی نشت نکند.
- [ ] در تفریق‌های `size_t` مثل `bufferLen - offset` پیش‌شرط `offset <= bufferLen` را بررسی کرده‌ام.

</div>
