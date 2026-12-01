<div dir="rtl">

# ماژول ۰۸: وقفه‌ها (`ISR`)، اتمیسیتی، بافر حلقوی `ISR ↔ Main` و تایمر `1 ms`

## باگ ساعت ۳ بامداد: وقتی `volatile` هست ولی عدد `255` یهو میشه `511`!

توی ماژول ۰۷ یاد گرفتیم هر متغیری بین `main` و وقفه (`ISR`) مشترک باشه باید `volatile` داشته باشه تا کامپایلر کشش نکنه. حالا فرض کنید یه تایمر سخت‌افزاری هر ۱ میلی‌ثانیه وقفه می‌زنه و `volatile uint32_t systemTickMs` رو یکی زیاد می‌کنه تا ما توی `main` زمان رو بدون `delay` اندازه بگیریم.

همه‌چیز ساعت‌ها عالی کار می‌کنه، تا اینکه ساعت ۳ بامداد روی یه میکروکنترلر **۸ بیتی مثل AVR** دستگاه یه پرش عجیب ۲۵۵ میلی‌ثانیه‌ای گزارش میده! چطور همچین چیزی ممکنه؟

بیاید لحظه خوندن عدد **`255` (`0x000000FF`)** توی `main()` رو بایت‌به‌بایت دنبال کنیم. پردازنده ۸ بیتی AVR نمی‌تونه ۴ بایت رو یه جا بخونه؛ برای خوندن یه `uint32_t` مجبوره **۴ تا دستور مجزا** از RAM بخونه:

<div dir="ltr">

```text
systemTickMs in SRAM = 0x000000FF (255 ms): [FF] [00] [00] [00]  (LSB -> MSB)

Step 1 (main):  Reads Byte 0 (LSB) = 0xFF
Step 2 (IRQ!):  Timer0 ISR fires right here! Increments systemTickMs: 255 -> 256
                SRAM is now 0x00000100:     [00] [01] [00] [00]
Step 3 (main):  Resumes and reads Byte 1 = 0x01, Byte 2 = 0x00, Byte 3 = 0x00
--------------------------------------------------------------------------------
Value assembled by main(): 0x000001FF = 511 ms !! (Neither 255 nor 256!)
```

</div>

به این فاجعه میگن **خواندن پاره‌شده (`Torn Read`)**!
کلمه `volatile` فقط به کامپایلر میگه «کشش نکن و هر بار برو از حافظه بخون»؛ اما هیچ تضمینی نمیده که این ۴ تا بایت یه تیکه و **اتمیک (`Atomic`)** خونده بشن و وسطش وقفه نیاد!

---

## ۱. وقفه (`ISR`) پشت صحنه چطور کار می‌کنه؟

وقفه یعنی یه سیگنال سخت‌افزاری (مثل سرریز تایمر یا رسیدن یه بایت روی UART) که اجرای عادی `main()` رو دقیقاً سر مرز یه دستور ماشین نگه می‌داره:
1. سخت‌افزار آدرس دستور بعدی `main()` رو می‌ذاره روی **Stack** و می‌پره توی روال سرویس وقفه از جدول **Interrupt Vector Table**.
2. روال `ISR` اجرا میشه (مثلاً `ISR(TIMER0_COMPA_vect)` روی AVR یا `SysTick_Handler()` روی STM32).
3. با دستور بازگشت وقفه (`RETI` توی AVR)، پردازنده برمی‌گرده دقیقاً سر همون نقطه‌ای از `main()` که متوقف شده بود.

### قوانین طلایی داخل `ISR`
- **خیلی سریع و سبک (چند میکروثانیه):** توی `ISR` هیچ‌وقت `printf`، `_delay_ms`، `malloc` یا محاسبات سنگین نذارید؛ تا وقتی توی `ISR` هستید، وقفه‌های دیگه پشت در می‌مونن و ممکنه بایت بعدی UART از دست بره!
- **فقط علامت‌زدن یا صف‌کردن:** کار `ISR` فقط اینه که شمارنده رو آپدیت کنه، یه پرچم `volatile` بذاره یا بایت رسیده رو سریع بندازه توی یه صف حلقوی؛ پردازش اصلی همیشه باید توی `main()` باشه.

---

## ۲. بخش بحرانی (`Critical Section`): Save & Restore به‌جای `sei()` کورکورانه!

برای اینکه جلوی Torn Read رو بگیریم، کافیه فقط برای ۳ تا ۵ تا دستورِ خوندن یا نوشتن متغیر مشترک، وقفه‌ها رو ببندیم، یه کپی سریع بگیریم و وضعیت قبلی رو برگردونیم.

یه اشتباه خیلی خطرناک بین تازه‌کارها اینه که می‌نویسن: `cli(); snap = tick; sei();`. چرا `sei()` مستقیم خطرناکه؟ چون اگه تابع شما از توی یه بخش بحرانی بزرگ‌تر (یا از داخل یه `ISR`) صدا زده بشه، `sei()` ناگهان وقفه‌ها رو **زودتر از موعد** باز می‌کنه!

توی فایل‌های [critical_section.h](./examples/critical_section.h) و [critical_section_avr.c](./examples/critical_section_avr.c) الگوی حرفه‌ای **ذخیره و بازیابی (`Save & Restore`)** رو پیاده کردیم:

<div dir="ltr">

```c
/* critical_section_avr.c */
CritState criticalSectionEnter(void) {
    CritState savedSreg = SREG; /* ذخیره وضعیت فعلی بیت I (Global Interrupt Enable) */
    cli();                      /* بستن موقت وقفه‌ها */
    return savedSreg;
}

void criticalSectionExit(CritState savedState) {
    SREG = savedState;          /* فقط اگه قبلاً باز بوده، دوباره باز میشه! */
}
```

</div>

حالا تابع `sysTickGetMs()` توی [sys_tick.c](./examples/sys_tick.c) خیلی تمیز و بدون Torn Read کار می‌کنه:

<div dir="ltr">

```c
uint32_t sysTickGetMs(void) {
    CritState state = criticalSectionEnter();
    uint32_t snapshot = systemTickMs;
    criticalSectionExit(state);
    return snapshot;
}
```

</div>

<div dir="ltr">

```text
Main loop                         Interrupt (ISR)
   |
   |-- criticalSectionEnter()     (Save SREG/PRIMASK & disable IRQs)
   |-- uint32_t snap = sysTickMs; (Atomic 4-byte copy, NO tear possible!)
   |-- criticalSectionExit(saved) (Restore previous IRQ state!)
   |
   |  (هر وقفه‌ای که منتظر مونده، دقیقاً همین‌جا سالم اجرا میشه!)
```

</div>

> [!NOTE]
> **نکته معماری ARM Cortex-M / STM32 (اتمیسیتی ۳۲ بیتی، `PRIMASK` و `DMA`):**
> 1. **خوندن تکی `uint32_t`:** روی **ARM Cortex-M (۳۲ بیتی)** یه دستور `LDR` تراز‌شده، کل ۴ بایت رو توی یه چرخه می‌خونه و مثل AVR دچار Torn Read نمیشه.
> 2. **پس چرا باز هم Critical Section توی STM32 لازمه؟** به محض اینکه عملیات **Read-Modify-Write** داشته باشید (مثل `counter++`، آپدیت هم‌زمان `head`/`tail`/`count` توی بافر حلقوی، یا خوندن ساختار چندفیلدی مثل `{timestampMs, rawSample}`)، یه وقفه NVIC با اولویت بالاتر باز هم وسطش میاد و خرابش می‌کنه! توی STM32 معادل `SREG` رجیستر **`PRIMASK`** هست:
>    ```c
>    uint32_t primask = __get_PRIMASK();
>    __disable_irq();
>    /* بخش بحرانی */
>    __set_PRIMASK(primask);
>    ```
>    (و برای شمارش اتمیک بدون بستن کل وقفه‌ها هم دستورات سخت‌افزاری `LDREX`/`STREX` رو داریم.)
> 3. **نکته DMA توی STM32:** اگه بافر رو با واحد **DMA** شریک هستید، بستن وقفه‌های CPU جلوی DMA رو نمی‌گیره! توی STM32 کنار Double-Buffer از مانع حافظه **`__DMB()`** استفاده می‌کنیم تا ترتیب نوشتن و خوندن CPU و DMA به هم نریزه.

#### مقایسه زنده اسمبلی خوندن `volatile uint32_t` روی Godbolt (`x86-64` در برابر `AVR`)
حتماً توی لینک پایین ببینید که `readTickUnsafe` روی `x86-64` یه دستور ۳۲ بیتی `mov` میده، ولی روی `AVR` چهار تا دستور مجزای `lds` تولید می‌کنه (دقیقاً همون جایی که Torn Read رخ میده!):
- [مقایسه زنده Torn Read روی Godbolt (x86-64 gcc vs AVR gcc)](https://godbolt.org/clientstate/eyJzZXNzaW9ucyI6W3siaWQiOjEsImxhbmd1YWdlIjoiYyIsInNvdXJjZSI6IiNpbmNsdWRlIDxzdGRpbnQuaD5cblxudm9sYXRpbGUgdWludDMyX3Qgc3lzVGlja01zID0gMFU7XG5cbi8qIE9uIDgtYml0IEFWUiwgYXNzZW1ibHkgbG9hZHMgNCBieXRlcyBvbmUgYnkgb25lIChjYW4gVE9STiBSRUFEISkgKi9cbnVpbnQzMl90IHJlYWRUaWNrVW5zYWZlKHZvaWQpIHtcbiAgICByZXR1cm4gc3lzVGlja01zO1xufVxuXG51aW50MzJfdCBlbGFwc2VkV3JhcFNhZmUodWludDMyX3Qgc3RhcnRNcywgdWludDMyX3Qgbm93TXMpIHtcbiAgICByZXR1cm4gKHVpbnQzMl90KShub3dNcyAtIHN0YXJ0TXMpO1xufVxuIiwiY29tcGlsZXJzIjpbeyJpZCI6ImNnMTQyIiwib3B0aW9ucyI6Ii1zdGQ9YzExIC1PMiAtV2FsbCAtV2V4dHJhIn0seyJpZCI6ImNhdnJnMTQyMCIsIm9wdGlvbnMiOiItbW1jdT1hdG1lZ2EzMjhwIC1zdGQ9YzExIC1PcyAtV2FsbCAtV2V4dHJhIn1dfV19)

---

## ۳. بافر حلقوی تک‌تولیدکننده / تک‌مصرف‌کننده (`SPSC Ring Buffer`)

وقتی بایت‌های UART تندتند توی `ISR` می‌رسن و `main()` سر فرصت پردازششون می‌کنه، به یه صف ثابت و بدون `malloc` بین تولیدکننده (`ISR`) و مصرف‌کننده (`Main`) نیاز داریم (**SPSC Ring Buffer**):

<div dir="ltr">

```text
Buffer [0 .. 15] (SPSC_RING_CAPACITY = 16):
   [ A1 ] [ B2 ] [ C3 ] [    ] [    ] ... [    ]
     ^                    ^
    tail (Main pops)     head (ISR pushes)
    count = 3
```

</div>

توی فایل‌های [spsc_ring.h](./examples/spsc_ring.h) و [spsc_ring.c](./examples/spsc_ring.c) همه اندیس‌های مشترک (`head`, `tail`, `count`) با `volatile` مشخص شدن و تغییرشون توی `main` داخل Critical Section محافظت شده:

<div dir="ltr">

```c
bool spscRingPushFromIsr(SpscRing *ring, uint8_t byteVal) {
    if (ring == NULL || ring->count >= SPSC_RING_CAPACITY) {
        return false; /* صف پر شده: داده‌های قبلی رو خراب نمی‌کنیم */
    }
    ring->buffer[ring->head] = byteVal;
    ring->head = (ring->head + 1U) % SPSC_RING_CAPACITY;
    ring->count = ring->count + 1U;
    return true;
}

bool spscRingPopFromMain(SpscRing *ring, uint8_t *outByte) {
    if (ring == NULL || outByte == NULL) {
        return false;
    }
    CritState state = criticalSectionEnter();
    if (ring->count == 0U) {
        criticalSectionExit(state);
        return false;
    }
    *outByte = ring->buffer[ring->tail];
    ring->tail = (ring->tail + 1U) % SPSC_RING_CAPACITY;
    ring->count = ring->count - 1U; /* RMW روی count؛ حتماً نیاز به Critical Section داره */
    criticalSectionExit(state);
    return true;
}
```

</div>

---

## ۴. تایمر تیک `1 ms` و ریاضیات ضدسرریز (`49.7` روز بدون باگ)

به‌جای اینکه توی حلقه اصلی `_delay_ms(10)` بذاریم و کل CPU رو بخوابونیم، یه تایمر سخت‌افزاری رو تنظیم می‌کنیم هر **۱ میلی‌ثانیه** وقفه بزنه:

### مقایسه تنظیمات AVR (`Timer0 CTC`) در برابر STM32 (`SysTick`)
توی فایل [avr/avr_main.c](./avr/avr_main.c) با کلاک `16 MHz` و مقسم (Prescaler) `64`:
- فرکانس شمارش تایمر میشه: `16,000,000 / 64 = 250,000 Hz` (هر تیک میشه `4 µs`).
- برای رسیدن به دوره `1 ms` (`1000 Hz`) دقیقاً `250` تیک می‌خوایم؛ چون شمارش از `0` شروع میشه، مقدار مقایسه (`OCR0A`) رو می‌ذاریم **`249`**:

<div dir="ltr">

```c
static void timer0Init1Ms(void) {
    TCCR0A = (uint8_t)(1U << WGM01);                 /* مد CTC (Clear Timer on Compare) */
    TCCR0B = (uint8_t)((1U << CS01) | (1U << CS00)); /* Prescaler = 64 */
    OCR0A = 249U;                                    /* (16MHz / 64) / 250 = 1000 Hz */
    TIMSK0 = (uint8_t)(1U << OCIE0A);                /* فعال‌سازی وقفه مقایسه A */
}

ISR(TIMER0_COMPA_vect) {
    sysTickIsrAdvance(1U);
}
```

</div>

و توی **ARM Cortex-M / STM32** تمام تراشه‌ها یه تایمر داخلی استاندارد به اسم **`SysTick`** دارن که فقط با یه خط `SysTick_Config(SystemCoreClock / 1000U);` و گذاشتن `sysTickIsrAdvance(1U)` توی `SysTick_Handler()` دقیقاً همین تیک `1 ms` رو می‌سازه!

### تله سرریز ۴۹/۷ روزه (`Wraparound-Safe Subtraction`)
شمارنده `uint32_t` با تیک `1 ms` بعد از حدود `49.7` روز پر میشه و برمی‌گرده به `0`.
- **روش شکسته:** `uint32_t target = startMs + 10U; while (nowMs < target) {}` ← اگه `startMs = 0xFFFFFFFC` باشه، `target` سرریز می‌کنه و میشه `0x00000006`؛ توی حالی که `nowMs` هنوز `0xFFFFFFFD` هست و شرط همون لحظه می‌پره!
- **روش ۱۰۰٪ دقیق با تفریق بدون علامت:**

<div dir="ltr">

```c
uint32_t elapsed = (uint32_t)(nowMs - startMs);
/* حتی وسط سرریز:
 * startMs = 0xFFFFFFFC, nowMs = 0x00000003
 * (uint32_t)(0x00000003U - 0xFFFFFFFCU) == 0x00000007U == 7 ms دقیق! */
```

</div>

خروجی واقعی دمو روی Host ([m08_atomicity_and_tick_demo.c](./examples/m08_atomicity_and_tick_demo.c)):

<!-- OUTPUT_START:m08_atomicity_and_tick_demo -->
<div dir="ltr">

```text
Tick wraparound: start=0xFFFFFFFC now=0x00000003 elapsed=7 ms
SPSC ring count before pop: 3
SPSC popped bytes: A1 B2 C3
```

</div>
<!-- OUTPUT_END:m08_atomicity_and_tick_demo -->

خروجی واقعی تایمر `Timer0` روی `ATmega328P` ([avr/avr_main.c](./avr/avr_main.c) در `simavr`):

<!-- OUTPUT_START:avr_m08_timer_tick -->
<div dir="ltr">

```text
AVR Timer0 Tick: elapsed=5 ms, rx=A1 B2
```

</div>
<!-- OUTPUT_END:avr_m08_timer_tick -->

---

## اشتباهاتی که باید مراقبشان باشید

> [!CAUTION]
> 1. **بسنده کردن به `volatile` برای متغیرهای چندبایتی در ISR:** روی AVR هشت‌بیتی خواندن `volatile uint16_t` یا `volatile uint32_t` بدون Critical Section دچار Torn Read می‌شود.
> 2. **زدن مستقیم `sei()` در انتهای بخش بحرانی:** اگر تابع درون یک بخش بحرانی تو در تو صدا زده شود، وقفه‌ها را زودتر باز می‌کند! همیشه `SREG` (یا `PRIMASK` در ARM) را Save و Restore کنید.
> 3. **جمع زدن تایم‌آوت (`now >= start + timeout`):** همیشه از تفریق `(uint32_t)(now - start) >= timeout` استفاده کنید.
> 4. **چاپ `printf` یا `delay` داخل `ISR`:** وقفه باید فقط پرچم/شمارنده یا صف حلقوی را به‌روز کند.

---

## تمرین‌ها

### تمرین ۱ (مقدماتی - بارم ۳): خواندن و نوشتن اتمیک ساختار سنسور (`AtomicSensorSample`)
ساختار مشترک زیر را بین `ISR` و `main` بدون امکان Torn Read بین `timestampMs` و `rawSample` ذخیره و بازیابی کنید (با محافظت `solCriticalEnter()` / `solCriticalExit()`):
<div dir="ltr">

```c
typedef struct {
    uint32_t timestampMs;
    int16_t rawSample;
} AtomicSensorSample;

bool atomicSampleWrite(const AtomicSensorSample *inSample);
bool atomicSampleRead(AtomicSensorSample *outSample);
```

</div>
- **شرایط مرزی:** در صورت `NULL` بودن اشاره‌گر مقدار `false` برگرداند..

### تمرین ۲ (مقدماتی - بارم ۳): بررسی انقضای مهلت زمانی (`hasTimeoutExpired`)
تابعی بنویسید که با تفریق بدون علامت بررسی کند آیا از `startTickMs` تا `nowTickMs` حداقل `timeoutMs` گذشته است یا نه:
<div dir="ltr">

```c
bool hasTimeoutExpired(uint32_t startTickMs, uint32_t nowTickMs, uint32_t timeoutMs);
```

</div>
- **شرایط مرزی:** عبور دقیق از مرز `UINT32_MAX` به `0` (مثلاً `start = 0xFFFFFFFCU`, `now = 0x00000003U`, `timeout = 7U` → `true`) و حالت `timeoutMs == 0U` (همیشه `true`).

### تمرین ۳ (متوسط - بارم ۵): صف رویداد `ISR ↔ Main` با شمارش سرریز (`IsrEventQueue`)
صف حلقوی ثابت ۸تایی برای انتقال رویدادهای ساختاریافته بین `ISR` و `main` به همراه شمارش رویدادهای از دست‌رفته (`droppedCount`) پیاده‌سازی کنید:
<div dir="ltr">

```c
#define ISR_EVENT_QUEUE_CAP 8U

typedef struct {
    uint8_t eventCode;
    uint16_t payload;
} IsrEvent;

typedef struct {
    IsrEvent items[ISR_EVENT_QUEUE_CAP];
    volatile size_t head;
    volatile size_t tail;
    volatile size_t count;
    volatile uint32_t droppedCount;
} IsrEventQueue;

void isrEventQueueInit(IsrEventQueue *q);
bool isrEventPush(IsrEventQueue *q, IsrEvent ev);
bool isrEventPop(IsrEventQueue *q, IsrEvent *outEv);
uint32_t isrEventDroppedCount(const IsrEventQueue *q);
```

</div>
- **شرایط مرزی:** هنگام پر بودن صف (`count >= 8U`)، `isrEventPush` مقدار `droppedCount` را یکی افزایش دهد و `false` برگرداند؛ حفاظت اتمیک روی `head`/`tail`/`count`/`droppedCount` و چک `NULL`.

### تمرین ۴ (متوسط - بارم ۵): تایمر نرم‌افزاری دوره‌ای و تک‌باره (`SoftTimer`)
بر مبنای تیک `1 ms` و بدون هیچ `delay`، تایمر نرم‌افزاری زیر را برای دو حالت تک‌باره (`oneShot = true`) و دوره‌ای (`oneShot = false`) پیاده‌سازی کنید:
<div dir="ltr">

```c
typedef struct {
    uint32_t startTickMs;
    uint32_t periodMs;
    bool oneShot;
    bool active;
} SoftTimer;

bool softTimerStart(SoftTimer *t, uint32_t nowMs, uint32_t periodMs, bool oneShot);
void softTimerStop(SoftTimer *t);
bool softTimerPoll(SoftTimer *t, uint32_t nowMs);
```

</div>
- **شرایط مرزی:** اگر `t == NULL || periodMs == 0U` بود `softTimerStart` مقدار `false` برگرداند. در `softTimerPoll`: اگر `!active` بود `false`؛ با رسیدن زمان (`(uint32_t)(nowMs - t->startTickMs) >= t->periodMs`) اگر `oneShot` بود `active = false` شود وگرنه `startTickMs += periodMs` (یا `nowMs`) برای دوره بعدی تنظیم و `true` برگردانده شود.

---

## چک‌لیست مرور پیش از رفتن به ماژول بعد

- [ ] می‌دانم چرا `volatile` به‌تنهایی جلوی Torn Read متغیرهای چندبایتی روی AVR را نمی‌گیرد و از الگوی Save/Restore (`SREG` / `PRIMASK`) استفاده می‌کنم.
- [ ] هرگز داخل `ISR` از `printf`، `malloc` یا `delay` استفاده نمی‌کنم؛ فقط بافر حلقوی یا پرچم را به‌روز می‌کنم.
- [ ] تمام محاسبات زمان غیرمسدودکننده را با تفریق ایمن `(uint32_t)(nowMs - startMs)` می‌نویسم.
- [ ] پیاده‌سازی تایمر `1 ms` در AVR (`Timer0` CTC با `OCR0A = 249`) و ARM Cortex-M (`SysTick`) را می‌شناسم.

</div>
