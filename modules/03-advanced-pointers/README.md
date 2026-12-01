<div dir="rtl">

# ماژول ۰۳: اشاره‌گرهای پیشرفته (`void *`، اشاره‌گر به اشاره‌گر `**` و امنیت Casting)

## خب دوستان، وقتی یه `*` معمولی دیگه جواب نمیده!

تا اینجا با `int32_t *` و `const char *` خیلی راحت آرایه‌ها و رشته‌ها رو مدیریت کردیم. اما همین که پامون رو می‌ذاریم توی کدهای عمومی‌تر و پروتکل‌های باینری، یهو می‌بینیم سه جا یه `*` ساده کم میاره:

1. **کپی‌کاری توابع برای تایپ‌های مختلف:** فرض کنید یه تابع تمیز برای جابه‌جا کردن دو تا `int32_t` نوشتید (`swapInt32`). حالا فردا برای `uint16_t` و `double` هم دقیقاً همون کار رو می‌خواید! منطق یکیه، اما بدون ابزار مناسب مجبورید سه تا تابع تکراری بنویسید.
2. **وقتی خودِ آدرس یه پوینتر باید عوض بشه:** فکر کنید `int32_t *buf = NULL;` دارید و می‌خواید یه تابع براش حافظه بگیره یا سایزش رو با `realloc` بزرگ‌تر کنه. اگه `buf` رو با `int32_t *` بفرستید توی تابع، تابع فقط یه کپی از آدرس می‌گیره و `buf` توی `main` همچنان `NULL` می‌مونه! (یا وقتی یه آرایه از رشته‌ها دارید که هر خونه‌اش خودش `const char *` هست و می‌خواید مرتبش کنید).
3. **تله خواندن مستقیم بافرهای خام:** فرض کنید یه بسته باینری `uint8_t rxBuf[6]` از پورت سریال رسیده و می‌خواید از بایت دوم به بعدش رو به‌عنوان یه `uint32_t` بخونید. اگه وسوسه بشید و بنویسید `*(uint32_t *)(rxBuf + 1)`، ممکنه روی ویندوز تصادفی کار کنه، اما روی پردازنده‌های ARM همون لحظه **HardFault** میده و توی استاندارد C هم با بهینه‌ساز کامپایلر خراب میشه!

بیایید ببینیم زبان C برای هر کدوم از این سه دردسر چه راه‌حل شیکی گذاشته.

---

## ۱. اشاره‌گر عمومی `void *` (کار با حافظه بدون وابستگی به تایپ)

خیلی ساده بگم: `void *` یعنی یه آدرس از حافظه که فعلاً روش برچسب نوع نزدیم. هر پوینتر داده‌ای می‌تونه راحت به `void *` تبدیل بشه؛ اما چون کامپایلر نمی‌دونه هر عنصر چند بایته، **اجازه ندارید** روی `void *` بنویسید `ptr++` یا `*ptr`.

خب پس چطور باهاش کار کنیم؟ خیلی راحت: کنار `void *`، سایز هر عنصر (`size_t elemSize`) رو هم می‌گیریم و توی تابع آدرس رو تبدیل به `uint8_t *` می‌کنیم تا بتونیم بایت‌به‌بایت جابه‌جاش کنیم:

<div dir="ltr">

```text
void *a ──(cast to uint8_t *)──> [ byte 0 ][ byte 1 ][ byte 2 ][ byte 3 ]
                                     ^--- کپی تکه به تکه بدون VLA
```

</div>

توی [m03_void_pointer_generic.c](./examples/m03_void_pointer_generic.c) می‌بینید چطور یه تابع `genericSwap` می‌نویسیم که هم `int32_t` و هم `double` (و هر چیز دیگه‌ای) رو بدون ساختن آرایه با طول متغیر روی Stack (VLA) تمیز جابه‌جا کنه:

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

یادمون هست توی ماژول ۰۲ گفتیم برای اینکه تابع بتونه مقدار یه `int32_t` بیرون رو عوض کنه، باید آدرسش (`int32_t *`) رو بفرستیم؟ دقیقاً با همون منطق، هر وقت تابع قراره **خودِ آدرسِ داخل یک اشاره‌گر** رو عوض کنه (یا وقتی با آرایه‌ای از رشته‌ها `const char *arr[]` سر و کار داریم)، باید یک ستاره بیشتر بذاریم، یعنی `**`!

<div dir="ltr">

```text
Caller:   int32_t *samples ──> [ old block or NULL ]
               ^
               | (&samples) passed as int32_t **outBuffer
Function: *outBuffer = resized;
```

</div>

### الگوی طلایی ضدنشت توی `realloc`
یه اشتباه خیلی معروف موقع بزرگ‌تر کردن بافر اینه که بنویسیم:
`ptr = realloc(ptr, newSize);`
خب چی میشه اگه حافظه پر باشه و `realloc` بره `NULL` برگردونه؟ همون آدرس قبلیِ `ptr` هم پاک میشه و یه تیکه حافظه تا آخر عمر برنامه بدون صاحب توی RAM می‌مونه (**Memory Leak**)!
پس همیشه نتیجه `realloc` رو توی یه متغیر کمکی مثل `resized` بگیرید و فقط وقتی `resized != NULL` بود، `*outBuffer` رو آپدیت کنید.

---

## ۳. قوانین Casting، تراز حافظه (`Alignment`) و `Strict Aliasing`

حالا بریم سراغ اون تله سوم که خیلی‌ها رو توی پروژه‌های واقعی گیر می‌ندازه. وقتی یه بافر `uint8_t[]` دارید و مستقیماً با کست به `uint32_t *` می‌خونیدش، هم‌زمان دو تا قانون مهم رو می‌شکنید:
1. **تراز حافظه (`Unaligned Access`):** یه عدد ۳۲ بیتی توی خیلی از معماری‌ها باید از آدرس مضرب ۴ خونده بشه؛ اما خانه شماره ۱ (`&rxBuf[1]`) مضرب ۴ نیست!
2. **قانون `Strict Aliasing`:** استاندارد C11 به کامپایلر اجازه میده فرض کنه یه `uint32_t *` و یه `uint8_t *` به دو تا چیز بی‌ربط اشاره می‌کنن، پس ممکنه ترتیب خوندن و نوشتن رو جابه‌جا کنه و باگ عجیب بسازه.

**راه‌حل تمیز و استاندارد چیه؟**
- استفاده از `memcpy(&decoded, &rawPacket[1], sizeof(decoded))`؛ نگران سرعتش نباشید، کامپایلرهای امروزی موقع بهینه‌سازی خودشون این `memcpy` رو تبدیل به سریع‌ترین دستور مجاز همون CPU می‌کنن.
- یا خوندن بایت‌به‌بایت از طریق `uint8_t *` (چون توی C11 نوع بایتی اجازه داره نمایش باینری هر داده‌ای رو بخونه).

توی مثال [m03_double_pointer_and_aliasing.c](./examples/m03_double_pointer_and_aliasing.c) هر دوی این تکنیک‌ها یعنی `**` و `memcpy` امن رو یکجا می‌بینید:

<!-- OUTPUT_START:m03_double_pointer_and_aliasing -->
<div dir="ltr">

```text
Buffer resized to 3: [10, 20, 30]
Sorted strings: ADC I2C SPI UART
Safe memcpy unaligned read: 0x12345678
```

</div>
<!-- OUTPUT_END:m03_double_pointer_and_aliasing -->

---

## اشتباهات رایج توی این بخش

> [!WARNING]
> 1. **حساب اشاره‌گر روی `void *`:** در C استاندارد `ptr + 1` روی `void *` مجاز نیست؛ ابتدا به `(uint8_t *)ptr` تبدیل کنید.
> 2. **ساخت بافر موقت متغیر روی Stack (`uint8_t temp[elemSize];`):** اگر `elemSize` بزرگ باشد، Stack محدود میکروکنترلر سرریز می‌کند؛ از یک بافر ثابت کوچک (مثل `uint8_t temp[64]`) و حلقه استفاده کنید.
> 3. **تبدیل ضمنی `char **` به `const char **`:** در C مجاز نیست و هشدار می‌دهد؛ امضای تابع را دقیقاً `const char **` یا `const char * const *` بنویسید.
> 4. **فراموش کردن کنترل سرریز قبل از ضرب در `malloc`/`realloc`:** همیشه بررسی کنید `newCapacity <= SIZE_MAX / sizeof(int32_t)`.

---

## تمرین‌ها

### تمرین ۱ (مقدماتی - بارم ۲): پر کردن و جستجوی جنریک با `void *`

دو تابع زیر را بدون VLA و با تبدیل امن به `uint8_t *` بنویسید:

<div dir="ltr">

```c
bool genericFill(void *buffer, size_t count, size_t elemSize, const void *pattern);
bool genericFindIndex(const void *arr, size_t count, size_t elemSize, const void *target, size_t *outIndex);
```

</div>

- **شرایط مرزی:** در صورت `NULL` بودن هر اشاره‌گر یا `elemSize == 0U` مقدار `false` برگرداند.

### تمرین ۲ (متوسط - بارم ۴): بافر پویا با `**` و `realloc` امن

توابع زیر را برای مدیریت یک آرایه پویا با `int32_t **` پیاده‌سازی کنید:

<div dir="ltr">

```c
bool dynamicPushBack(int32_t **outBuffer, size_t *outSize, size_t *outCapacity, int32_t value);
bool dynamicRemoveAt(int32_t *buffer, size_t *outSize, size_t index);
void dynamicFree(int32_t **outBuffer, size_t *outSize, size_t *outCapacity);
```

</div>

- **شرایط مرزی:** رشد ظرفیت به‌صورت دو برابر، کنترل سرریز `SIZE_MAX`، حفظ اشاره‌گر قبلی در صورت شکست `realloc` و چک کردن `index >= *outSize`.

### تمرین ۳ (متوسط - بارم ۴): مرتب‌سازی و جستجو در آرایه رشته‌ها (`**`)

توابع زیر را برای کار با آرایه‌ای از رشته‌ها (`const char *`) بنویسید:

<div dir="ltr">

```c
bool sortStringArray(const char **arr, size_t count, bool ascending);
bool findStringInArray(const char *const *arr, size_t count, const char *target, size_t *outIndex);
bool binarySearchStrings(const char *const *arr, size_t count, const char *target, size_t *outIndex);
```

</div>

- **شرایط مرزی:** کنترل `mid == 0U` در جستجوی دودویی و مقایسه با `(unsigned char)`.

### تمرین ۴ (پیشرفته - بارم ۴): یافتن اولین الگو از میان مجموعه‌ای از رشته‌ها

تابعی بنویسید که آرایه‌ای از الگوهای رشته‌ای را در یک متن جستجو کند و اولین وقوع را (هم مکان شروع در متن و هم اندیس الگو) برگرداند:

<div dir="ltr">

```c
bool findFirstMatchingPattern(const char *text,
                              const char *const *patterns,
                              size_t patternCount,
                              size_t *outTextOffset,
                              size_t *outPatternIndex);
```

</div>

- **شرایط مرزی:** الگوهای `NULL` یا خالی (`""`) نادیده گرفته شوند و اگر هیچ الگویی پیدا نشد `false` برگرداند.

### تمرین ۵ (پیشرفته - بارم ۴): خواندن امن عدد ۳۲ بیتی از بافر باینری

تابعی بنویسید که بدون کست مستقیم `*(uint32_t *)`، یک عدد `uint32_t` را از آفست دلخواه بافر بخواند:

<div dir="ltr">

```c
bool readUint32Safely(const uint8_t *buffer, size_t bufferLen, size_t offset, uint32_t *outValue);
```

</div>

- **شرایط مرزی:** بدون سرریز جمع، چک کند `offset <= bufferLen` و `bufferLen - offset >= sizeof(uint32_t)`.

---

## چک‌لیست مرور پیش از رفتن به ماژول بعد

- [ ] هیچ `void *` را بدون کست به `uint8_t *` جابه‌جا نکرده‌ام.
- [ ] هیچ بافر باینری را مستقیماً به `uint16_t *` یا `uint32_t *` کست نکرده‌ام (فقط `memcpy` یا دسترسی بایتی).
- [ ] در `realloc` همیشه از اشاره‌گر موقت برای جلوگیری از نشت حافظه استفاده کرده‌ام.

</div>
