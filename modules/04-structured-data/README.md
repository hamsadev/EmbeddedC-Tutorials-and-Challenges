<div dir="rtl">

# ماژول ۰۴: داده‌های ساخت‌یافته (`struct`، `enum`)، دیتابیس دانشجو و `Alignment`/`Padding`

## آزمایشگاه باگ‌های همگام‌سازی: وقتی ۳ آرایه جدا علیه شما توطئه می‌کنن!

تصور کنید قراره اطلاعات ۱۶ تا دانشجو (شماره دانشجویی، نام، سن و معدل) رو توی برنامه نگه دارید. اولش شاید به ذهنمون برسه چند تا آرایه موازی تعریف کنیم:

<div dir="ltr">

```c
uint32_t ids[16];
char names[16][32];
uint8_t ages[16];
float gpas[16];
```

</div>

تا وقتی فقط قراره با یه حلقه `for` چاپشون کنیم همه‌چیز خوبه؛ اما همین که بخواید دانشجوها رو بر اساس معدل مرتب کنید یا یکی رو از وسط حذف کنید، کافیه یادتون بره آرایه `ages` رو هم هم‌زمان با `ids` و `gpas` جابه‌جا کنید — یهو اسم یه دانشجو می‌چسبه به معدل و سنِ یکی دیگه!

تازه کنار این، دو تا دردسر دیگه هم خیلی زود خودشو نشون میده:
1. **کدهای خطای گنگ:** توابع خطاها رو با اعداد مرموز مثل `-1` یا `-2` برمی‌گردونن که یه ماه دیگه خودمون هم یادمون میره `-2` دقیقاً یعنی «ظرفیت پره» یا «دانشجو پیدا نشد».
2. **معمای مصرف RAM پنهان:** حتی وقتی داده‌ها رو می‌ریزیم توی یه `struct`، یهو می‌بینیم جمع سایز فیلدها `13` بایته ولی `sizeof(struct)` شده **`24` بایت**! روی میکروکنترلری که کل RAMش فقط ۲ کیلوبایته، این ۱۱ بایت اضافه توی یه آرایه ۱۰۰تایی میشه **۱۱۰۰ بایت هدررفت خاموش**.

---

## ۱. بسته‌بندی داده با `struct` و قرارداد خوانای خطا با `enum`

با `struct` همه ویژگی‌های مربوط به یه چیز رو توی یه بسته واحد قفل می‌کنیم تا با جابه‌جا کردن یه خونه، همه فیلدها با هم جابه‌جا بشن؛ و با `typedef` براش یه اسم خوش‌دست به سبک **`PascalCase` بدون پسوند `_t`** (چون `_t` توی POSIX رزرو شده) می‌ذاریم:

<div dir="ltr">

```c
#define MAX_NAME_LEN 32U
#define MAX_STUDENTS 16U

typedef enum {
    DB_OK = 0,
    DB_ERR_NULL,
    DB_ERR_FULL,
    DB_ERR_NOT_FOUND,
    DB_ERR_DUPLICATE,
    DB_ERR_INVALID_ARG
} DbStatus;

typedef struct {
    uint32_t id;
    float gpa;
    uint8_t age;
    char name[MAX_NAME_LEN];
} Student;

typedef struct {
    Student records[MAX_STUDENTS];
    size_t count;
} StudentDb;
```

</div>

### دو تا نکته کلیدی موقع کار با `struct` و اشاره‌گرها
1. **عملگر `.` در برابر `->`:** وقتی متغیر از نوع خودِ ساختاره (`Student s;`) با نقطه میریم سراغ فیلدها (`s.gpa`)؛ ولی وقتی اشاره‌گر داریم (`const Student *p`)، به‌جای نوشتن شلوغِ `(*p).gpa` از فلش استفاده می‌کنیم: **`p->gpa`**.
2. **چرا پاس دادن `struct` به‌صورت By-Value ممنوعه؟** ساختار `Student` خودش `44` بایت و `StudentDb` بالای `700` بایته! اگه بنویسید `void printDb(StudentDb db)`، هر بار صدا زدن کل ۷۰۰ بایت روی **Stack** کپی میشه (که روی AVR دوکیلوبایتی فاجعه‌باره). پس همیشه آدرسش رو بفرستید:
   - برای خواندن بدون دستکاری: `const Student *student`
   - برای تغییر دادن: `StudentDb *db`

---

## ۲. کالبدشکافی پروژه دیتابیس دانشجو (`student_db.h` / `student_db.c`)

توی فایل‌های [student_db.h](./examples/student_db.h) و [student_db.c](./examples/student_db.c) کل دیتابیس رو روی اصول Embedded C سوار کردیم: **ظرفیت ثابت (`MAX_STUDENTS`) بدون `malloc` و VLA**، **اعتبارسنجی ورودی قبل از تغییر دادن وضعیت** و **برگردوندن نتیجه با `DbStatus`**:

<div dir="ltr">

```c
DbStatus studentDbAdd(StudentDb *db, const Student *student) {
    if (db == NULL || student == NULL) {
        return DB_ERR_NULL;
    }
    if (!isValidStudent(student)) {
        return DB_ERR_INVALID_ARG;
    }
    if (db->count >= MAX_STUDENTS) {
        return DB_ERR_FULL;
    }
    for (size_t i = 0U; i < db->count; i++) {
        if (db->records[i].id == student->id) {
            return DB_ERR_DUPLICATE;
        }
    }

    db->records[db->count] = *student;
    db->records[db->count].name[MAX_NAME_LEN - 1U] = '\0'; /* مطمئن می‌شیم رشته حتماً بسته است */
    db->count++;
    return DB_OK;
}
```

</div>

و توی جستجو (`studentDbFindById`) دقیقاً همون الگوی اشاره‌گر به اشاره‌گر (`const Student **outStudent`) از ماژول ۰۳ به دردمون می‌خوره تا آدرس رکورد اصلی رو بدون کپی کردن کل `Student` برگردونیم و هم‌زمان `DbStatus` هم داشته باشیم:

<div dir="ltr">

```c
DbStatus studentDbFindById(const StudentDb *db, uint32_t id, const Student **outStudent) {
    if (db == NULL || outStudent == NULL) {
        return DB_ERR_NULL;
    }
    for (size_t i = 0U; i < db->count; i++) {
        if (db->records[i].id == id) {
            *outStudent = &db->records[i];
            return DB_OK;
        }
    }
    *outStudent = NULL;
    return DB_ERR_NOT_FOUND;
}
```

</div>

خروجی واقعی دمو ([m04_student_db_demo.c](./examples/m04_student_db_demo.c)):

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

## ۳. راز سایز `struct`: تراز حافظه (`Alignment`) و `Padding`

حالا بیایید به یه معمای باحال نگاه کنیم! یه ساختار داریم با سه تا فیلد:
- `uint8_t flag` (۱ بایت)
- `double timestamp` (۸ بایت)
- `int32_t sampleId` (۴ بایت)

روی کاغذ `1 + 8 + 4 = 13` بایت میشه، اما روی PC و ARM وقتی `sizeof` می‌گیریم میگه شده **`24` بایت**! خب این ۱۱ بایت اضافه از کجا اومد؟

### قانون تراز طبیعی (`Natural Alignment`)
پردازنده‌های ۳۲ و ۶۴ بیتی حافظه رو تک‌بایت نمی‌خونن؛ توی دسته‌های ۴ یا ۸ بایتی می‌خونن. کامپایلر برای اینکه سرعت خوندن نیاد پایین یا سخت‌افزار خطا نده، دو تا قانون رو اجرا می‌کنه:
1. **تراز هر فیلد:** هر فیلد با تراز `A` (معمولاً همون `sizeof(field)` توی PC و ARM، و `1` توی AVR) باید توی آفستی **مضرب `A`** بشینه. اگه بین فیلدها جا خالی بمونه، کامپایلر بایت‌های خالی (**Internal Padding**) می‌ذاره.
2. **تراز کل ساختار (`Trailing Padding`):** اندازه کل `struct` هم باید **مضرب بزرگ‌ترین ترازِ اعضاش** باشه! چرا؟ چون اگه یه آرایه `UnoptimizedRecord arr[4]` بسازید، خونه `arr[1]` دقیقاً بعد از `arr[0]` شروع میشه و فیلد `double` توی `arr[1]` هم همچنان باید روی آدرس مضرب ۸ بیفته!

بیاید هر سه تا حالت رو بایت‌به‌بایت بشماریم و با هم مقایسه کنیم:

<div dir="ltr">

```text
1) UnoptimizedRecord: { uint8_t flag; double timestamp; int32_t sampleId; }
   flag@0 (1B) -> 7B padding needed so timestamp sits at multiple of 8!
   timestamp@8 (8B) -> ends at 16
   sampleId@16 (4B) -> ends at 20 -> 4B trailing pad to reach multiple of 8 = 24B!
   | flag(1) | ---- pad(7) ---- | timestamp(8) | sampleId(4) | pad(4) | = 24 bytes

2) OptimizedRecord: { double timestamp; int32_t sampleId; uint8_t flag; }
   timestamp@0 (8B) -> ends at 8
   sampleId@8  (4B) -> multiple of 4, ends at 12
   flag@12     (1B) -> ends at 13 -> 3B trailing pad to reach multiple of 8 = 16B!
   | timestamp(8) | sampleId(4) | flag(1) | pad(3) | = 16 bytes (33% RAM saved!)

3) PackedRecord (#pragma pack(push, 1)):
   | flag(1) | timestamp(8) | sampleId(4) | = 13 bytes (ZERO padding, but UNALIGNED!)
```

</div>

می‌بینید؟ فقط با چیدن فیلدها از **بزرگ به کوچیک** (`double` ← `int32_t` ← `uint8_t`) بدون هیچ ریسک سخت‌افزاری، **۸ بایت از ۲۴ بایت** مجانی صرفه‌جویی کردیم!

خروجی واقعی [m04_padding_and_alignment.c](./examples/m04_padding_and_alignment.c) با `offsetof` و `%zu`:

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
اگه واقعاً مجبور شدید Padding رو صفر کنید، حتماً جفت `push` و `pop` رو بذارید تا تنظیمات تراز بقیه فایل‌های هدر به هم نریزه:

<div dir="ltr">

```c
#pragma pack(push, 1)
typedef struct {
    uint8_t flag;
    double timestamp;
    int32_t sampleId;
} PackedRecord;
#pragma pack(pop)
```

</div>

> [!CAUTION]
> **هشدار سخت‌افزاری (`Unaligned Access` / `HardFault` در ARM Cortex-M):**
> روی **AVR (۸ بیتی)** تراز ۱ بایتی است و خواندن `PackedRecord` بدون کرش انجام می‌شود؛ اما در `PackedRecord` بالا فیلد `timestamp` در آفست `1` و `sampleId` در آفست `9` نشسته است! روی **ARM Cortex-M0** گرفتن آدرس `&packed->sampleId` و خواندنش مستقیماً **`HardFault`** می‌زند (و در **Cortex-M3/M4** در دستورات چندکلمه‌ای یا با فعال‌بودن `UNALIGN_TRP` منجر به `UsageFault`/`HardFault` می‌شود و کامپایلر هم هشدار `-Waddress-of-packed-member` می‌دهد). بنابراین هرگز به اعضای یک `struct` فشرده اشاره‌گر مستقیم نگیرید؛ فیلدها را با `memcpy` به یک متغیر محلی تراز‌شده کپی کنید!

#### مقایسه زنده روی Godbolt Compiler Explorer (`x86_64` در برابر `AVR`)

بیاید توی مرورگر به چشم خودمون ببینیم چطور همین دو تا `struct` روی کامپیوتر و AVR با ترازهای کاملاً متفاوت کامپایل میشن:
- [باز کردن مقایسه Alignment در Godbolt (x86-64 gcc vs AVR gcc)](https://godbolt.org/clientstate/eyJzZXNzaW9ucyI6W3siaWQiOjEsImxhbmd1YWdlIjoiYyIsInNvdXJjZSI6IiNpbmNsdWRlIDxzdGRkZWYuaD5cbiNpbmNsdWRlIDxzdGRpbnQuaD5cblxudHlwZWRlZiBzdHJ1Y3Qge1xuICAgIHVpbnQ4X3QgZmxhZztcbiAgICBkb3VibGUgdGltZXN0YW1wO1xuICAgIGludDMyX3Qgc2FtcGxlSWQ7XG59IFVub3B0aW1pemVkUmVjb3JkO1xuXG50eXBlZGVmIHN0cnVjdCB7XG4gICAgZG91YmxlIHRpbWVzdGFtcDtcbiAgICBpbnQzMl90IHNhbXBsZUlkO1xuICAgIHVpbnQ4X3QgZmxhZztcbn0gT3B0aW1pemVkUmVjb3JkO1xuXG5zaXplX3QgZ2V0U2l6ZXModm9pZCkge1xuICAgIHJldHVybiBzaXplb2YoVW5vcHRpbWl6ZWRSZWNvcmQpICogMTAwICsgc2l6ZW9mKE9wdGltaXplZFJlY29yZCk7XG59XG4iLCJjb21waWxlcnMiOlt7ImlkIjoiY2cxNDIiLCJvcHRpb25zIjoiLXN0ZD1jMTEgLU8yIC1XYWxsIC1XZXh0cmEifSx7ImlkIjoiY2F2cmcxNDIwIiwib3B0aW9ucyI6Ii1tbWN1PWF0bWVnYTMyOHAgLXN0ZD1jMTEgLU9zIC1XYWxsIC1XZXh0cmEifV19XX0)

---

## اشتباهات رایج

> [!WARNING]
> 1. **پاس‌دادن `struct` بزرگ به‌صورت By-Value:** همیشه `const StructName *` ارسال کنید تا Stack سرریز نکند.
> 2. **فراموش‌کردن بستن رشته هنگام کپی دستی یا `strncpy`:** پس از کپی نام داخل `char name[M04_STR_LEN]` حتماً خانه آخر (`[M04_STR_LEN - 1U]`) را `'\0'` بگذارید.
> 3. **خواندن مستقیم `enum` با `scanf("%d")` یا رشته با `scanf("%s")`:** از `fgets` برای متن و از اعتبارسنجی محدوده `enum` قبل از کست استفاده کنید.
> 4. **چاپ `sizeof` یا `offsetof` با `%lu`:** هر دو از نوع `size_t` هستند و فقط با `%zu` چاپ می‌شوند.

---

## تمرین‌ها

> تمام ساختارها با `PascalCase` بدون `_t`، ظرفیت ثابت (`M04_STR_LEN = 32U`, `M04_MAX_ENROLLED = 16U`, `M04_MAX_SPEAKERS = 12U`، بدون VLA) و با `const *` پیاده‌سازی شوند. کدهای وضعیت یکپارچه:
> `typedef enum { STATUS_OK = 0, STATUS_ERR_NULL, STATUS_ERR_EMPTY, STATUS_ERR_FULL, STATUS_ERR_NOT_FOUND, STATUS_ERR_DUPLICATE, STATUS_ERR_OUT_OF_RANGE } StatusCode;`

### بخش الف: تمرین‌های `struct` و `enum` (۱ تا ۱۰)

| شماره | ساختارها و پروتوتایپ دقیق | نیازمندی و شرایط مرزی | بارم |
|---|---|---|---|
| **۱** | **توسعه دیتابیس دانشجو (`Student`):**<br>فیلدها: `uint32_t id; float gpa; uint8_t age; char name[32];`<br>`StatusCode sortStudentsByGpa(Student *students, size_t count, bool descending);`<br>`StatusCode updateStudentGpa(Student *students, size_t count, uint32_t id, float newGpa);` | چک `NULL` (`STATUS_ERR_NULL`)، `count == 0U` (`STATUS_ERR_EMPTY`)، معدل خارج از `[0.0f, 20.0f]` (`STATUS_ERR_OUT_OF_RANGE`) و عدم وجود شناسه (`STATUS_ERR_NOT_FOUND`). | ۳ |
| **۲** | **مدیریت خودرو (`Car`):**<br>فیلدها: `uint32_t price; uint16_t year; char model[32];`<br>`StatusCode findCheapestCar(const Car *cars, size_t count, const Car **outCar);` | اگر `cars == NULL \|\| outCar == NULL` بود `STATUS_ERR_NULL` و اگر `count == 0U` بود `STATUS_ERR_EMPTY`. | ۳ |
| **۳** | **مرتب‌سازی کتاب‌ها (`Book`):**<br>فیلدها: `uint32_t price; uint16_t pages; char title[32]; char author[32];`<br>`StatusCode sortBooksByPrice(Book *books, size_t count, bool ascending);` | بررسی `NULL` و `count == 0U` (`STATUS_ERR_EMPTY`)؛ برای `count == 1U` بدون زیرریز `STATUS_OK`. | ۴ |
| **۴** | **فیلتر محصولات فروشگاه (`Product`):**<br>فیلدها: `uint32_t code; uint32_t price; uint16_t stock; char name[32];`<br>`StatusCode filterAffordableProducts(const Product *products, size_t count, uint32_t maxPrice, Product *outList, size_t outCapacity, size_t *outCount);` | استخراج کالاهای با `stock > 0U && price <= maxPrice`؛ اگر `outCapacity` کم آمد `STATUS_ERR_FULL` و مقداردهی `*outCount`. | ۳ |
| **۵** | **حساب بانکی (`BankAccount`):**<br>فیلدها: `int64_t balanceCents; uint32_t accountNumber; char owner[32];`<br>`StatusCode findRichestAccount(const BankAccount *accounts, size_t count, const BankAccount **outAccount);` | پشتیبانی صحیح از موجودی منفی؛ بازگشت `STATUS_ERR_EMPTY` روی `count == 0U`. | ۴ |
| **۶** | **مدیریت فیلم‌ها با `enum MovieGenre`:**<br>`enum`: `GENRE_ACTION`, `GENRE_DRAMA`, `GENRE_SCIFI`, `GENRE_DOCUMENTARY`, `GENRE_COUNT`<br>`Movie`: `MovieGenre genre; uint16_t year; float rating; char title[32];`<br>`StatusCode filterMoviesByGenre(const Movie *movies, size_t count, MovieGenre genre, const Movie **outList, size_t outCapacity, size_t *outCount);` | اگر `genre >= GENRE_COUNT` (یا منفی) بود `STATUS_ERR_OUT_OF_RANGE`؛ در صورت پر شدن `outList` مقدار `STATUS_ERR_FULL`. | ۵ |
| **۷** | **مدیریت وضعیت دستگاه (`ElectronicDevice`, `DeviceState`):**<br>`enum DeviceState { DEV_OFF = 0, DEV_PREPARING, DEV_ON };`<br>`ElectronicDevice`: `DeviceState state; char name[32]; char model[32];`<br>`size_t promotePreparingDevices(ElectronicDevice *devices, size_t count);` | تبدیل تمام دستگاه‌های `DEV_PREPARING` به `DEV_ON` و بازگرداندن تعداد تغییر یافته‌ها (`0U` روی `NULL`). | ۵ |
| **۸** | **دوره آموزشی (`Course`, `CourseType`):**<br>`enum CourseType { COURSE_GENERAL = 0, COURSE_CORE, COURSE_ELECTIVE };`<br>`Course`: `CourseType type; uint32_t code; uint8_t credits; char title[32]; Student enrolled[16]; size_t enrolledCount;`<br>`StatusCode enrollStudentInCourse(Course *course, const Student *student);` | چک `NULL`، تکراری بودن `student->id` (`STATUS_ERR_DUPLICATE`) و پر شدن ظرفیت `16` (`STATUS_ERR_FULL`). | ۶ |
| **۹** | **کنفرانس علمی (`Conference`, `ConferenceScope`, `Speaker`):**<br>`enum ConferenceScope { CONF_NATIONAL = 0, CONF_INTERNATIONAL };`<br>`Speaker`: `char name[32]; char topic[32];`<br>`Conference`: `ConferenceScope scope; char title[32]; char location[32]; Speaker speakers[12]; size_t speakerCount;`<br>`StatusCode addSpeakerToConference(Conference *conf, const Speaker *speaker);` | چک `NULL`، تکراری بودن نام سخنران یا پر شدن ظرفیت `12` (`STATUS_ERR_FULL`). | ۶ |
| **۱۰** | **یکپارچه‌سازی `StatusCode`:** اعمال کامل کدهای خطای `STATUS_OK` تا `STATUS_ERR_OUT_OF_RANGE` در تمام توابع `۱` تا `۹`. | صفر عدد جادویی (`-1`/`-2`) و پوشش همه حالت‌های مرزی. | ۴ |

### بخش ب: تمرین‌های `Alignment` و `Padding` (۱ تا ۵)

| شماره | ساختارها و نیازمندی | نکات کلیدی و خروجی مورد انتظار | بارم |
|---|---|---|---|
| **۱** | تعریف `AlignSample1 { uint16_t a; uint8_t b; int32_t c; }` و محاسبه `sizeof` و `offsetof` هر فیلد. | چاپ با `%zu` و توضیح جایگاه `1` بایت Padding بین `b` و `c` (روی PC برابر `8` بایت). | ۳ |
| **۲** | مقایسه `AlignNaive24 { uint8_t c; double d; int32_t i; }` و `AlignOptimized16 { double d; int32_t i; uint8_t c; }`. | اثبات کاهش سایز از **۲۴ به ۱۶ بایت** با ترتیب نزولی تراز. | ۴ |
| **۳** | تحلیل `AlignOptimized16 arr[4]` و نقش **Trailing Padding**. | توضیح اینکه چرا `3` بایت پایان هر عنصر برای تراز `double` عنصر بعدی ضروری است. | ۵ |
| **۴** | مقایسه `sizeof` در سه حالت `AlignNaive24` (۲۴B)، `AlignOptimized16` (۱۶B) و `AlignPacked13` (۱۳B با `#pragma pack(push, 1)`/`pop`). | اطمینان از بازیابی تراز پیش‌فرض پس از `pop` (ساختار بعدی دوباره تراز عادی داشته باشد). | ۴ |
| **۵** | خواندن ایمن فیلد `int32_t i` از ساختار فشرده‌شده با `memcpy`:<br>`uint32_t readPackedInt32Safely(const AlignPacked13 *packed);` | کپی با `memcpy(&val, (const uint8_t *)packed + offsetof(AlignPacked13, i), sizeof(val))` بدون گرفتن `&packed->i` و بدون هشدار `-Waddress-of-packed-member`. | ۵ |

---

## چک‌لیست مرور پیش از رفتن به ماژول بعد

- [ ] به یاد دارم روی AVR تراز ۱ بایتی است؛ بنابراین همان `struct` ممکن است روی ویندوز/STM32 ۱۶ بایت و روی AVR ۱۳ بایت باشد!
- [ ] تمام `typedef`ها به سبک `PascalCase` بدون `_t` هستند و برای کدهای خطا به جای `-1`/`-2` از `enum` استفاده کرده‌ام.
- [ ] تمام `struct`های بزرگ با `const *` ارسال شده‌اند و هیچ VLA یا `scanf("%s")` در کد ندارم.
- [ ] برای خواندن فیلد از یک `struct` فشرده (`packed`) فقط از `memcpy` استفاده می‌کنم تا روی ARM دچار `HardFault` نشوم.

</div>
