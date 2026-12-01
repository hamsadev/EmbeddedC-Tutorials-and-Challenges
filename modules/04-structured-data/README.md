<div dir="rtl">

# ماژول ۰۴: داده‌های ساخت‌یافته (`struct`, `enum`)، دیتابیس دانشجو و Alignment/Padding

## خب دوستان، وقتی متغیرهای تکی و آرایه‌های جدا کم میارن!

تصور کنید قراره اطلاعات ۱۶ تا دانشجو (شماره دانشجویی، نام، سن و معدل) رو توی برنامه نگه دارید. اولش شاید به ذهنمون برسه سه تا آرایه جدا تعریف کنیم:

<div dir="ltr">

```c
char names[16][32];
uint32_t ids[16];
float gpas[16];
```

</div>

تا وقتی فقط قراره چاپشون کنیم همه‌چیز خوبه؛ اما همین که بخواید دانشجوها رو بر اساس معدل مرتب کنید یا یکی رو حذف کنید، کافیه یادتون بره یکی از این سه تا آرایه رو هم‌زمان جابه‌جا کنید — یهو اسم یه دانشجو می‌چسبه به معدل یکی دیگه!

تازه کنار این، دو تا دردسر دیگه هم خیلی زود خودشو نشون میده:
1. توابع خطاها رو با اعداد گنگ مثل `-1` یا `-2` برمی‌گردونن که یه هفته دیگه خودمون هم یادمون میره `-2` دقیقاً یعنی چی.
2. حتی وقتی داده‌ها رو می‌ریزیم توی یک `struct`، یهو می‌بینیم حافظه‌ای که گرفته خیلی بیشتر از جمع سایز فیلدهاست! روی میکروکنترلری که کل RAMش فقط ۲ کیلوبایته، این بایت‌های هدررفته خیلی گرون تموم میشه.

---

## ۱. دسته‌بندی داده‌ها با `struct` و کد خطای خوانا با `enum`

راه‌حل اول اینه که همه‌ی ویژگی‌های مربوط به یک چیز رو توی یه بسته به اسم `struct` جمع کنیم و با `typedef` یه اسم خوش‌دست (با سبک `PascalCase` بدون `_t` مثل `Student` و `StudentDb`) براش بذاریم. برای نتیجه کار توابع هم به‌جای اعداد مرموز، از `enum` استفاده می‌کنیم تا کد خودش با آدم حرف بزنه:

<div dir="ltr">

```c
typedef enum {
    DB_OK = 0,
    DB_ERR_NULL,
    DB_ERR_FULL,
    DB_ERR_NOT_FOUND,
    DB_ERR_DUPLICATE,
    DB_ERR_INVALID_ARG
} DbStatus;
```

</div>

### طراحی دیتابیس دانشجو با حافظه ثابت و امن
توی فایل‌های [student_db.h](./examples/student_db.h) و [student_db.c](./examples/student_db.c) کل دیتابیس دانشجو رو روی سه تا اصل مهندسی سوار کردیم:
1. **ظرفیت ثابت (`MAX_STUDENTS`):** بدون آرایه‌های متغیر روی استک (VLA) و بدون تخصیص‌های پراکنده.
2. **ورودی امن:** دوری کامل از `scanf("%s", ...)` که راحت می‌تونه بافر اسم رو سرریز کنه.
3. **پاس دادن با اشاره‌گر `const Student *`:** کپی کردن کل یه `struct` بزرگ روی Stack هم سرعت رو می‌گیره و هم RAM می‌سوزونه؛ با فرستادن اشاره‌گر، فقط یک آدرس میره توی تابع.

خروجی واقعی برنامه [m04_student_db_demo.c](./examples/m04_student_db_demo.c) رو ببینید:

<!-- OUTPUT_START:m04_student_db_demo -->
<div dir="ltr">

```text
Total students: 3
Found: ID=1002, Name=Sara Karimi, Age=22, GPA=19.25
Average GPA: 18.50
After removing 1001, total: 2
```

</div>
<!-- OUTPUT_END:m04_student_db_demo -->

---

## ۲. راز سایز `struct`: تراز حافظه (`Alignment`) و `Padding`

حالا بیایید به یه معمای باحال نگاه کنیم! یه ساختار داریم با سه تا فیلد: یه `uint8_t` (۱ بایت)، یه `double` (۸ بایت) و یه `int32_t` (۴ بایت). روی کاغذ جمعشون میشه **۱۳ بایت**. اما وقتی ازش `sizeof` می‌گیریم، می‌بینیم شده **۲۴ بایت**! خب این ۱۱ بایت اضافه از کجا اومد؟

داستان اینه که پردازنده‌های ۳۲ و ۶۴ بیتی برای اینکه داده رو سریع و توی یه چرخه بخونن، هر داده `N` بایتی رو توی آدرسی مضرب `N` می‌چینن. اگه فیلد قبلی جاش رو پر نکرده باشه، کامپایلر مجبور میشه وسطش بایت خالی (**Padding**) بگذاره تا فیلد بعدی روی آدرس تراز خودش بشینه.

**اولین و بی‌خطرترین راه‌حل: چیدن فیلدها از بزرگ به کوچیک!**
فقط با عوض کردن جای فیلدها (`double` → `int32_t` → `uint8_t`) بدون هیچ ریسک سخت‌افزاری، سایز این `struct` از **۲۴ بایت میاد روی ۱۶ بایت** (یعنی ۳۳٪ صرفه‌جویی مجانی توی RAM!):

<div dir="ltr">

```text
UnoptimizedRecord (24 bytes):
| flag (1B) | --- pad (7B) --- | timestamp (8B) | sampleId (4B) | pad (4B) |

OptimizedRecord (16 bytes):
| timestamp (8B) | sampleId (4B) | flag (1B) | pad (3B) |

PackedRecord (13 bytes - via #pragma pack(push, 1)):
| flag (1B) | timestamp (8B) | sampleId (4B) |
```

</div>

توی [m04_padding_and_alignment.c](./examples/m04_padding_and_alignment.c) می‌تونید با `offsetof` و `sizeof` (`%zu`) دقیقاً ببینید هر فیلد سر چه بایتی نشسته:

<!-- OUTPUT_START:m04_padding_and_alignment -->
<div dir="ltr">

```text
UnoptimizedRecord size = 24 bytes (flag@0, timestamp@8, sampleId@16)
OptimizedRecord   size = 16 bytes (timestamp@0, sampleId@8, flag@12)
PackedRecord      size = 13 bytes (flag@0, timestamp@1, sampleId@9)
```

</div>
<!-- OUTPUT_END:m04_padding_and_alignment -->

### کنترل دقیق Padding با `#pragma pack(push, 1)` / `pop`
اگه واقعاً مجبور شدید Padding رو صفر کنید، حتماً از جفت `#pragma pack(push, 1)` و `#pragma pack(pop)` (یا `__attribute__((packed))`) استفاده کنید تا تنظیمات تراز بقیه فایل‌های پروژه به هم نریزه.

> [!CAUTION]
> **هشدار سخت‌افزاری (`Unaligned Access` / `HardFault` در ARM Cortex-M):**
> روی معماری **AVR** داده‌ها با تراز ۱ بایتی هم بدون کرش خوانده می‌شوند، اما روی **ARM Cortex-M0** هر دسترسی خارج از تراز به داده ۲ یا ۴ بایتی مستقیماً **HardFault** می‌زند (و در **Cortex-M3/M4** هم در دستورات چندکلمه‌ای یا با فعال‌بودن `UNALIGN_TRP` منجر به `UsageFault`/`HardFault` می‌شود). بنابراین هیچ‌وقت از روی یک `struct` فشرده‌شده اشاره‌گر مستقیم به اعضایش نگیرید (مثلاً `&packed.sampleId`). همیشه فیلدها را با `memcpy` استخراج کنید و در ماژول‌های ۰۵ و ۰۶ روش پورتابل انتقال باینری را می‌بینیم.

#### مقایسه زنده روی Godbolt Compiler Explorer (`x86_64` در برابر `AVR`)

بیایید توی مرورگر به چشم خودمون ببینیم چطور همین دو تا `struct` روی کامپیوتر و AVR با ترازهای کاملاً متفاوت کامپایل میشن:
- [باز کردن مقایسه Alignment در Godbolt (x86-64 gcc vs AVR gcc)](https://godbolt.org/clientstate/eyJzZXNzaW9ucyI6W3siaWQiOjEsImxhbmd1YWdlIjoiYyIsInNvdXJjZSI6IiNpbmNsdWRlIDxzdGRkZWYuaD5cbiNpbmNsdWRlIDxzdGRpbnQuaD5cblxudHlwZWRlZiBzdHJ1Y3Qge1xuICAgIHVpbnQ4X3QgZmxhZztcbiAgICBkb3VibGUgdGltZXN0YW1wO1xuICAgIGludDMyX3Qgc2FtcGxlSWQ7XG59IFVub3B0aW1pemVkUmVjb3JkO1xuXG50eXBlZGVmIHN0cnVjdCB7XG4gICAgZG91YmxlIHRpbWVzdGFtcDtcbiAgICBpbnQzMl90IHNhbXBsZUlkO1xuICAgIHVpbnQ4X3QgZmxhZztcbn0gT3B0aW1pemVkUmVjb3JkO1xuXG5zaXplX3QgZ2V0U2l6ZXModm9pZCkge1xuICAgIHJldHVybiBzaXplb2YoVW5vcHRpbWl6ZWRSZWNvcmQpICogMTAwICsgc2l6ZW9mKE9wdGltaXplZFJlY29yZCk7XG59XG4iLCJjb21waWxlcnMiOlt7ImlkIjoiY2cxNDIiLCJvcHRpb25zIjoiLXN0ZD1jMTEgLU8yIC1XYWxsIC1XZXh0cmEifSx7ImlkIjoiY2F2cmcxNDIwIiwib3B0aW9ucyI6Ii1tbWN1PWF0bWVnYTMyOHAgLXN0ZD1jMTEgLU9zIC1XYWxsIC1XZXh0cmEifV19XX0)

---

## اشتباهات رایج

> [!WARNING]
> 1. **پاس دادن `struct` بزرگ به‌صورت By-Value:** همیشه `const StructName *` ارسال کنید تا Stack سرریز نکند.
> 2. **ناسازگاری نوع فیلد با مقدار:** مثلاً ریختن معدل اعشاری در `int` و چاپ با `%f`.
> 3. **خواندن مستقیم `enum` با `scanf("%d")` یا رشته با `scanf("%s")`:** از `fgets` برای متن و از متغیر عددی با بررسی محدوده برای `enum` استفاده کنید.
> 4. **چاپ `sizeof` با `%lu`:** همیشه فقط `%zu` بنویسید.

---

## تمرین‌ها

### بخش الف: تمرین‌های `struct` و `enum` (۱ تا ۱۰)

> تمام ساختارها با `PascalCase` بدون `_t`، ظرفیت ثابت (بدون VLA) و ارسال با `const *` پیاده‌سازی شوند.

| شماره | سوال و نیازمندی | قرارداد و شرایط مرزی | بارم |
|---|---|---|---|
| **۱** | **توسعه دیتابیس دانشجو (`StudentDb`):** افزودن مرتب‌سازی بر اساس معدل و تابع به‌روزرسانی معدل با `id`. | بازگشت `DbStatus` برای خطاهای `NULL`, `INVALID_ARG`, `NOT_FOUND`. | ۳ |
| **۲** | **مدیریت خودرو (`Car`):** `Car` شامل مدل، سال تولید و قیمت، و تابع `findCheapestCar` برای یافتن ارزان‌ترین خودرو. | روی `count == 0U` یا `NULL` کد خطا برگرداند. | ۳ |
| **۳** | **مرتب‌سازی کتاب‌ها (`Book`):** مرتب‌سازی لیست کتاب‌ها بر اساس قیمت به صورت صعودی و نزولی. | ایمن روی `count == 0U`. | ۴ |
| **۴** | **فیلتر محصولات فروشگاه (`Product`):** استخراج محصولاتی که قیمتشان کمتر از سقف مشخص است و موجودی بالای صفر دارند. | کپی با کنترل ظرفیت بافر خروجی (`outCapacity`). | ۳ |
| **۵** | **حساب بانکی (`BankAccount`):** یافتن حساب با بیشترین موجودی (`int64_t balanceCents`). | بازگرداندن نتیجه از طریق `const BankAccount **outAccount`. | ۴ |
| **۶** | **مدیریت فیلم‌ها با `enum MovieGenre`:** فیلتر کردن فیلم‌های یک ژانر خاص. | اعتبارسنجی محدوده `enum`. | ۵ |
| **۷** | **مدیریت وضعیت دستگاه (`ElectronicDevice`, `DeviceState`):** تبدیل دستگاه‌های در وضعیت `DEV_PREPARING` به `DEV_ON`. | بازگرداندن تعداد دستگاه‌های تغییر یافته (`size_t`). | ۵ |
| **۸** | **دوره آموزشی (`Course`, `CourseType`):** نگهداری مشخصات دوره و لیست دانشجویان ثبت‌نامی با ظرفیت ثابت (`MAX_ENROLLED`). | جلوگیری از ثبت‌نام تکراری و پر شدن ظرفیت. | ۶ |
| **۹** | **کنفرانس علمی (`Conference`, `ConferenceScope`):** نگهداری لیست سخنرانان با ظرفیت ثابت و ثبت سخنران جدید. | ارسال همه `struct`ها با اشاره‌گر. | ۶ |
| **۱۰** | **یکپارچه‌سازی کد خطا با `enum StatusCode`:** پوشش کامل خطاهای `NULL`، خالی بودن، پر بودن و خارج از بازه در تمام توابع بالا. | پرهیز از اعداد جادویی `-1`/`-2`. | ۴ |

### بخش ب: تمرین‌های Alignment و Padding (۱ تا ۵)

| شماره | سوال | نکات کلیدی | بارم |
|---|---|---|---|
| **۱** | ساخت `struct` شامل `uint16_t`، `uint8_t` و `int32_t`، محاسبه و چاپ `sizeof` و `offsetof` هر فیلد. | چاپ با `%zu` و توضیح جایگاه Padding. | ۳ |
| **۲** | بهینه‌سازی ساختار `struct { uint8_t c; double d; int32_t i; }` و اثبات کاهش سایز از **۲۴ به ۱۶ بایت**. | ترتیب نزولی بر اساس تراز (`double` → `int32_t` → `uint8_t`). | ۴ |
| **۳** | تحلیل آرایه‌ای از `struct` (مانند `Record arr[4]`) و نقش Trailing Padding در انتهای ساختار. | توضیح تراز عنصر بعدی آرایه. | ۵ |
| **۴** | مقایسه اندازه ساختار در سه حالت: خام، بهینه‌شده و `#pragma pack(push, 1)`/`pop`. | حصول اطمینان از بازیابی تراز بعد از `pop`. | ۴ |
| **۵** | خواندن ایمن یک فیلد از `struct` فشرده‌شده با `memcpy` و `offsetof` (بدون گرفتن اشاره‌گر مستقیم به عضو). | بدون هشدار `-Waddress-of-packed-member`. | ۵ |

---

## چک‌لیست مرور پیش از رفتن به ماژول بعد

- [ ] به یاد دارم روی AVR تراز ۱ بایتی است؛ بنابراین همان `struct` ممکن است روی ویندوز ۱۶ بایت و روی AVR سیزده بایت فضا بگیرد!
- [ ] تمام `typedef`ها `PascalCase` بدون `_t` هستند.
- [ ] تمام `struct`های بزرگ با `const *` به توابع ارسال شده‌اند.
- [ ] هیچ VLA یا `scanf("%s")` در کد ندارم.

</div>
