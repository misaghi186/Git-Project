# mygit — سیستم کنترل نسخه سفارشی (VCS) از صفر

<div align="center">

![C++](https://img.shields.io/badge/C++-17-blue?logo=c%2B%2B)
![OpenSSL](https://img.shields.io/badge/OpenSSL-SHA--1-green?logo=openssl)
![libcurl](https://img.shields.io/badge/libcurl-HTTP-orange)
![License](https://img.shields.io/badge/License-MIT-yellow)

**پیاده‌سازی کامل یک سیستم کنترل نسخه (VCS) از صفر در محیط خط فرمان (CLI) به زبان C++17 با ساختارهای داده اختصاصی**

پروژه‌ی درس **ساختمان داده** — دانشگاه اصفهان، دانشکده مهندسی کامپیوتر

</div>

---

## 📋 فهرست مطالب

- [معرفی پروژه](#-معرفی-پروژه)
- [ویژگی‌ها](#-ویژگی‌ها)
- [معماری پروژه](#-معماری-پروژه)
- [ساختار داده‌های اختصاصی](#-ساختار-داده‌های-اختصاصی)
- [پیش‌نیازها](#-پیش‌نیازها)
- [نصب و کامپایل](#-نصب-و-کامپایل)
- [اجرا](#-اجرا)
- [دستورات](#-دستورات)
- [بخش‌های امتیازی](#-بخش‌های-امتیازی)
- [ساختار پروژه](#-ساختار-پروژه)
- [محدودیت‌ها](#-محدودیت‌ها)
- [نویسنده](#-نویسنده)

---

## 🎯 معرفی پروژه

**mygit** یک سیستم کنترل نسخه سفارشی (Version Control System) است که به طور کامل **از صفر** و در محیط خط فرمان (CLI) به زبان **C++17** پیاده‌سازی شده است. هدف اصلی این پروژه، درک عمیق سازوکار داخلی ابزارهای کنترل نسخه مانند Git و پیاده‌سازی عملی مفاهیم درس ساختمان داده است.

### ویژگی کلیدی

- ❌ **بدون استفاده از ساختارهای داده آماده** کتابخانه استاندارد (مانند `std::vector`، `std::map`، `std::stack`، `std::queue` و ...)
- ✅ **ساختارهای داده اختصاصی** از صفر پیاده‌سازی شده‌اند
- ✅ **معماری ۶ لایه‌ای** با جهت وابستگی یک‌طرفه
- ✅ **پشتیبانی از ۵ بخش امتیازی** (ماشین زمان، درخت پیشوندی، ربات اطلاع‌رسانی، مدیریت فایل، نمایش درختی شاخه‌ها)

---

## ✨ ویژگی‌ها

### قابلیت‌های پایه

- **مدیریت مخزن**: `init`, `config`, `status`, `ls-files`
- **مدیریت کامیت**: `add`, `commit`, `log`, `show`, `revert`
- **شاخه‌بندی**: `branch`, `checkout`, `tree`, `search`
- **ادغام**: `merge`, `resolve` (با تشخیص تعارض و رفع آن)
- **همگام‌سازی ریموت**: `remote`, `push`, `pull`, `clone`
- **اسنپ‌شات هوشمند**: فایل‌های بدون تغییر با اشاره‌گر مستقیم (بدون کپی فیزیکی)

### قابلیت‌های امتیازی

- **۳. ماشین زمان و بازگردانی**: `reset` (سه سطح `--soft`, `--mixed`, `--hard`), `reset --undo`, `undo` با `MyStack` و `UNDO_STACK`
- **۴. درخت پیشوندی (MyTrie)**: `search --prefix` (case-insensitive، با `MyPriorityQueue`)
- **۷. ربات اطلاع‌رسانی**: اتصال به بله (Bale) با `BotClient` + `BotService` (Long Polling + Thread)
- **۹. مدیریت فایل و FileTree**: `touch`, `write`, `cat`, `mkdir`, `cd`, `ls`, `rm`, `tree` با `FileTree`
- **۱۰. نمایش درختی شاخه‌ها**: `BranchTree::printTree` با `forkCommitId` و علامت `*` برای شاخه فعال

---

## 🏗️ معماری پروژه

پروژه بر اساس **معماری ۶ لایه‌ای** با **جهت وابستگی یک‌طرفه** سازمان‌دهی شده است:

```
┌─────────────────────────────────────────────┐
│  Layer 6: View (ConsoleView)                │
│  دریافت دستورات CLI و نمایش خروجی           │
└────────────────────┬────────────────────────┘
                     │
                     ▼
┌─────────────────────────────────────────────┐
│  Layer 5: Service                           │
│  منطق تجاری (Commit, Merge, Reset, Undo,    │
│  Remote, Bot)                               │
└────────────────────┬────────────────────────┘
                     │
                     ▼
┌─────────────────────────────────────────────┐
│  Layer 4: Storage                           │
│  مدیریت ذخیره‌سازی و بازیابی فایل‌ها در      │
│  .mygit                                     │
└────────────────────┬────────────────────────┘
                     │
                     ▼
┌─────────────────────────────────────────────┐
│  Layer 3: Algorithms                        │
│  Hasher (SHA-1), DiffEngine (3-way merge)   │
└────────────────────┬────────────────────────┘
                     │
                     ▼
┌─────────────────────────────────────────────┐
│  Layer 2: DataStructures                    │
│  MyArrayList, MyHashMap, AVLTree, BST,      │
│  MyLinkedList, MyPriorityQueue, BranchTree, │
│  MyTrie, MyStack, FileTree                  │
└────────────────────┬────────────────────────┘
                     │
                     ▼
┌─────────────────────────────────────────────┐
│  Layer 1: Core                              │
│  Commit, Branch, Repository, Config,        │
│  Conflict, MergeState, TrackedFile,         │
│  RefTable, StagingArea                      │
└─────────────────────────────────────────────┘
```

### قوانین وابستگی

- **View** فقط به **Service** وابسته است.
- **Service** فقط از طریق **Interface** با **Storage** ارتباط دارد.
- **Storage** فقط به **Core** و **DataStructures** وابسته است.
- **Core**, **DataStructures**, **Algorithms** کاملاً **ایزوله** هستند.

---

## 🧱 ساختار داده‌های اختصاصی

تمامی ساختارهای داده از صفر پیاده‌سازی شده‌اند:

| ساختار | فایل | کاربرد |
|--------|------|--------|
| `MyArrayList<T>` | `datastructures/MyArrayList.h` | آرایه پویا (لیست فایل‌ها، خروجی‌ها) |
| `MyHashMap<K,V>` | `datastructures/MyHashMap.h` | جدول هش (RefTable، visited) |
| `AVLTree<K,V>` | `datastructures/AVLTree.h` | درخت AVL (StagingArea، فایل‌های کامیت) |
| `BST<K,V>` | `datastructures/BST.h` | درخت جستجوی دودویی (کامیت‌ها) |
| `MyLinkedList<T>` | `datastructures/MyLinkedList.h` | لیست پیوندی دوطرفه (کامیت‌های شاخه) |
| `MyPriorityQueue<T>` | `datastructures/MyPriorityQueue.h` | صف اولویت (Max-Heap) برای جستجو |
| `BranchTree` | `datastructures/BranchTree.h` | درخت شاخه‌ها (first-child/next-sibling) |
| `MyTrie` | `datastructures/MyTrie.h` | درخت پیشوندی (جستجوی پیشوندی) |
| `MyStack<T>` | `datastructures/MyStack.h` | پشته (Undo) |
| `FileTree` | `datastructures/FileTree.h` | درخت فایل‌ها (نمایش `tree`) |

---

## 📦 پیش‌نیازها

- **کامپایلر C++17** (`g++` یا `clang++`)
- **OpenSSL** (برای SHA-1 در `Hasher`)
- **libcurl** (برای ربات اطلاع‌رسانی و ارتباطات شبکه)
- **nlohmann/json** (header-only — فایل `json.hpp` در `src/`)

### نصب OpenSSL

| سیستم‌عامل | دستور نصب |
|-----------|-----------|
| **Ubuntu/Debian** | `sudo apt install libssl-dev` |
| **Windows (vcpkg)** | `vcpkg install openssl:x64-windows` |
| **Windows (MSYS2)** | `pacman -S mingw-w64-x86_64-openssl` |
| **Windows (نصب دستی)** | [Win32 OpenSSL](https://slproweb.com/products/Win32OpenSSL.html) |
| **macOS (Homebrew)** | `brew install openssl` |

### نصب libcurl

| سیستم‌عامل | دستور نصب |
|-----------|-----------|
| **Ubuntu/Debian** | `sudo apt install libcurl4-openssl-dev` |
| **Windows (vcpkg)** | `vcpkg install curl` |
| **macOS (Homebrew)** | `brew install curl` |

---

## 🔨 نصب و کامپایل

```bash
# 1. کلون کردن مخزن
git clone https://github.com/your-username/Git-Project-Amirreza.git
cd Git-Project-Amirreza

# 2. کامپایل
cd src
g++ -std=c++17 -I. main.cpp core/*.cpp storage/*.cpp service/*.cpp view/*.cpp algorithms/*.cpp -o main -lssl -lcrypto -lcurl

# 3. اجرا
./main init
```

### توضیح پرچم‌های کامپایل

| پرچم | توضیح |
|------|-------|
| `-std=c++17` | استفاده از استاندارد C++17 (برای `std::filesystem`) |
| `-I.` | مسیر include (ریشه‌ی `src/`) |
| `-lssl` | لینک کتابخانه SSL/TLS (شامل EVP) |
| `-lcrypto` | لینک کتابخانه crypto (شامل SHA-1) |
| `-lcurl` | لینک کتابخانه HTTP (برای `BotClient`) |

### نکته‌ی macOS (Apple Silicon)

```bash
g++ -std=c++17 -I. main.cpp core/*.cpp ... -o main \
    -L/opt/homebrew/opt/openssl/lib -lssl -lcrypto -lcurl
```

### نکته‌ی Windows (vcpkg)

```bash
g++ -std=c++17 -I. main.cpp core/*.cpp ... -o main ^
    -lssl -lcrypto -lcurl
```

---

## 🚀 اجرا

### قالب کلی

```bash
./main <command> [args...]
```

### سناریوی کامل

```bash
# 1. راه‌اندازی مخزن
./main init

# 2. تنظیمات کاربر
./main config user.name "Amir"
./main config user.email "amir@example.com"

# 3. افزودن و کامیت
echo "hello" > a.txt
./main add a.txt
./main commit -m "first commit"
./main log

# 4. شاخه‌بندی
./main branch feature
./main checkout feature
echo "world" > b.txt
./main add b.txt
./main commit -m "feature commit"
./main checkout main
./main merge feature

# 5. همگام‌سازی ریموت
./main remote ../remote
./main push
./main clone ../remote

# 6. جستجو
./main search "commit"
./main search --prefix "com"

# 7. ماشین زمان
./main reset --mixed <commit-id>
./main reset --undo
```

---

## 📖 دستورات

### دستورات پایه

| دستور | توضیح | مثال |
|-------|-------|------|
| `init` | راه‌اندازی مخزن | `./main init` |
| `config <key> [value]` | تنظیم/نمایش config | `./main config user.name "Amir"` |
| `status` | وضعیت فایل‌ها | `./main status` |
| `ls-files` | لیست فایل‌های تحت رهگیری | `./main ls-files` |
| `add <file>` | افزودن به staging | `./main add a.txt` |
| `commit -m "msg"` | ساخت کامیت | `./main commit -m "first"` |
| `log` | تاریخچه کامیت‌ها | `./main log` |
| `show <id>` | جزئیات کامیت | `./main show 7562305` |
| `revert <id>` | بازگردانی کامیت | `./main revert 0b9e639` |
| `branch [name]` | لیست/ایجاد شاخه | `./main branch feature` |
| `checkout <name>` | جابه‌جایی | `./main checkout feature` |
| `tree [--files] [dir]` | نمایش درختی شاخه‌ها/فایل‌ها | `./main tree --files` |
| `search <keyword>` | جستجو در پیام‌ها | `./main search "fix"` |
| `search --prefix <prefix>` | جستجوی پیشوندی (MyTrie) | `./main search --prefix "com"` |
| `merge <branch>` | ادغام شاخه | `./main merge feature` |
| `resolve <file> --ours/--theirs/--manual` | رفع تعارض | `./main resolve a.txt --ours` |
| `remote [url]` | تنظیم/نمایش remote | `./main remote ../remote` |
| `push` | ارسال به remote | `./main push` |
| `pull` | دریافت از remote | `./main pull` |
| `clone <url>` | کپی مخزن remote | `./main clone ../remote` |
| `reset [--soft\|--mixed\|--hard] <id>` | ماشین زمان | `./main reset --hard 5351090` |
| `reset --undo` | بازگردانی آخرین reset | `./main reset --undo` |
| `undo` | بازگردانی آخرین عملیات | `./main undo` |

### دستورات مدیریت فایل

| دستور | توضیح | مثال |
|-------|-------|------|
| `touch <file>` | ساخت فایل خالی | `./main touch notes.txt` |
| `write [-a] <file> "<text>"` | نوشتن/افزودن به فایل | `./main write notes.txt "hello\nworld"` |
| `cat <file>` | نمایش محتوا | `./main cat notes.txt` |
| `mkdir <dir>` | ساخت پوشه | `./main mkdir docs` |
| `cd <dir>` | تغییر پوشه فعلی | `./main cd docs` |
| `ls [<dir>]` | لیست فایل‌ها/پوشه‌ها | `./main ls` |
| `rm [-r] <path>` | حذف فایل/پوشه | `./main rm -r temp` |
| `tree [<dir>]` | نمایش درخت فایل‌ها | `./main tree docs` |

---

## 🏆 بخش‌های امتیازی

### ۳. ماشین زمان و بازگردانی

- `reset` در سه سطح: `--soft`، `--mixed` (پیش‌فرض)، `--hard`
- `reset --undo` با `MyStack` و ذخیره‌ی `UNDO_STACK` در `.mygit/UNDO_STACK`
- `undo` برای `commit`، `merge`، `revert`، `reset`، `pull`
- پیش‌شرط‌ها: Detached HEAD، merge نیمه‌کاره، تاریخچه، تأیید `y/n` برای `--hard`

**فایل‌ها:** `service/UndoService.h/.cpp`، `service/CommitService.h/.cpp`

### ۴. درخت پیشوندی (MyTrie)

- `search --prefix <prefix>` — case-insensitive
- خروجی: شاخه‌ها + کامیت‌ها (با `MyPriorityQueue`، بدون تکرار با `MyHashMap`)
- ذخیره‌ی `commitId` در گره پایان کلمه

**فایل‌ها:** `datastructures/MyTrie.h`، `service/HistoryService.h/.cpp`

### ۷. ربات اطلاع‌رسانی

- `BotClient` (libcurl + nlohmann/json)
- `BotService` (std::thread + Long Polling)
- دستورات `/status`، `/log`، `/push`، `/pull`
- اعلان خودکار `push` و `merge conflict`
- چک `ALLOWED_USERS`، توکن از `BOT_TOKEN`
- API بله: `https://tapi.bale.ai/bot`

**فایل‌ها:** `service/BotClient.h/.cpp`، `service/BotService.h/.cpp`

### ۹. مدیریت فایل و FileTree

- دستورات `touch`، `write`، `cat`، `mkdir`، `cd`، `ls`، `rm`
- `FileTree` در `datastructures/`
- `currentDir` در `.mygit/CURRENT_DIR`
- `resolvePath` برای مسیرهای نسبی
- منع خروج از ریشه و حذف `.mygit`

**فایل‌ها:** `datastructures/FileTree.h`، `view/ConsoleView.h/.cpp`

### ۱۰. نمایش درختی شاخه‌ها

- `BranchTree::printTree` با `forkCommitId` و علامت `*` برای شاخه فعال
- `branch` (بدون ورودی) درخت را نمایش می‌دهد
- کاراکترهای `├──` و `└──`

**فایل‌ها:** `datastructures/BranchTree.h`، `service/BranchService.h/.cpp`

---

## 📁 ساختار پروژه

```
Git-Project-Amirreza/
├── README.md
├── .gitignore
├── report.pdf
├── CMakeLists.txt
└── src/
    ├── main.cpp
    ├── json.hpp
    ├── core/
    │   ├── Branch.h/.cpp
    │   ├── Commit.h/.cpp
    │   ├── Config.h/.cpp
    │   ├── Conflict.h/.cpp
    │   ├── MergeState.h/.cpp
    │   ├── PullRequest.h/.cpp
    │   ├── RefTable.h
    │   ├── Repository.h/.cpp
    │   ├── StagingArea.h
    │   └── TrackedFile.h/.cpp
    ├── datastructures/
    │   ├── AVLTree.h
    │   ├── BST.h
    │   ├── BranchTree.h
    │   ├── FileTree.h
    │   ├── MyArrayList.h
    │   ├── MyHashMap.h
    │   ├── MyLinkedList.h
    │   ├── MyPriorityQueue.h
    │   ├── MyStack.h
    │   └── MyTrie.h
    ├── algorithms/
    │   ├── Hasher.h/.cpp
    │   └── DiffEngine.h/.cpp
    ├── storage/
    │   ├── AVLStagingArea.h/.cpp
    │   ├── FileManager.h/.cpp
    │   ├── HashMapRefTable.h/.cpp
    │   ├── IRepositoryStorage.h
    │   └── RepositoryStorage.h/.cpp
    ├── service/
    │   ├── BotClient.h/.cpp
    │   ├── BotService.h/.cpp
    │   ├── BranchService.h/.cpp
    │   ├── CommitService.h/.cpp
    │   ├── HistoryService.h/.cpp
    │   ├── MergeService.h/.cpp
    │   ├── RemoteService.h/.cpp
    │   ├── RepositoryService.h/.cpp
    │   ├── UndoService.h/.cpp
    │   └── WorkspaceService.h/.cpp
    └── view/
        └── ConsoleView.h/.cpp
```

---

## ⚠️ محدودیت‌ها

- **امنیت ریسمانی (Thread-Safety):** قفل `storageMutex` صرفاً درون `BotService` استفاده شده است. `ConsoleView` و `BotService` هم‌زمان به `storage` دسترسی دارند که ممکن است باعث data race شود (در تست‌های معمولی مشکلی نیست).
- **ساخت مجدد MyTrie:** `MyTrie` در هر بار اجرای `search --prefix` از نو ساخته می‌شود (persistent نیست).
- **فیلترینگ Groq:** سرویس Groq از IP ایران مسدود است. برای استفاده از `commit --auto` و `explain` نیاز به VPN یا Relay است (در این پروژه پیاده‌سازی نشده).

---

## 👨‍💻 نویسنده

**امیررضا میثاقی**

- شماره دانشجویی: `4043623017`
- دانشگاه اصفهان — دانشکده مهندسی کامپیوتر
- درس: ساختمان داده
- استاد: دکتر فاطمی
- نیمسال: پاییز ۱۴۰۵

---

## 📄 مجوز

این پروژه برای اهداف آموزشی در درس ساختمان داده دانشگاه اصفهان توسعه داده شده است.

---

<div align="center">

**ساخته شده با ❤️ و C++17**

</div>