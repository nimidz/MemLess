#include "i18n.h"
#include <stdio.h>

static int g_langIdx = 0;

static const LPCWSTR kLangNames[I18N_LANG_COUNT] = {
    L"English",
    L"Arabic",
    L"Bulgarian",
    L"Catalan",
    L"Chinese (Simplified)",
    L"Chinese (Traditional)",
    L"Czech",
    L"Dutch",
    L"French",
    L"German",
    L"Hebrew",
    L"Hungarian",
    L"Indonesian",
    L"Italian",
    L"Japanese",
    L"Kazakh",
    L"Korean",
    L"Persian",
    L"Polish",
    L"Portuguese (Brazil)",
    L"Portuguese",
    L"Romanian",
    L"Russian",
    L"Serbian (Cyrillic)",
    L"Serbian (Latin)",
    L"Slovak",
    L"Spanish",
    L"Swedish",
    L"Turkish",
    L"Ukrainian",
    L"Vietnamese"
};

/* Full 31-language translation matrix indexed by [langIdx][I18nKey] */
static const LPCWSTR kTranslations[I18N_LANG_COUNT][STR_KEY_COUNT] = {
    /* 0: English */
    {
        L"&Action", L"&Monitor", L"&Settings", L"&Help", L"&Less Memory", L"E&xit",
        L"&About MemLess", L"Less Memory", L"\x25BE Memory Details", L"\x25B8 Memory Details", L"Memory Pool", L"Used",
        L"Free", L"Load", L"Physical RAM", L"Page File", L"Commit Charge", L"System Cache",
        L"Kernel Paged", L"Kernel Non-Paged", L"&Open MemLess", L"Clean areas", L"Clean when above", L"Clean every",
        L"&Settings...", L"Disabled", L"Cleaning", L"Auto-Clean", L"General", L"Tray",
        L"About", L"Reset", L"Back", L"Regions", L"Exclude processes", L"Auto-Clean",
        L"Clean above (%)", L"Clean every (min)", L"Pause in fullscreen", L"Hotkey", L"Flush:", L"General",
        L"Start with Windows", L"Run as Admin (skip UAC)", L"Start minimized", L"Confirm before flush", L"Always on top", L"Tray notifications",
        L"Language:", L"Icon && Colors", L"Icon style:", L"Solid box", L"Transparent text", L"Text font:",
        L"Normal color:", L"Warning (%):", L"Critical (%):", L"Mouse Clicks", L"Left click:", L"Middle click:",
        L"Example: obs64.exe; game.exe", L"Open / Hide", L"Less memory", L"Do nothing", L"Config && Info", L"* Requires Administrator privileges.\n\nFlush auto-elevates via UAC when needed.",
        L"Open MemLess.ini", L"About MemLess", L"MemLess v1.0.0\nLess Memory Usage, More Performance\n\nLightweight Native Win32 Memory Monitor & Flush Utility\nCompatible with Windows 7 SP1 - Windows 11", L"No memory regions are selected in Settings.", L"Flush selected memory regions now?", L"Next >",
        L"Install", L"Cancel", L"I accept the terms of the License Agreement", L"Destination Folder:", L"Browse...", L"Select options to install:",
        L"Create Desktop shortcut", L"Create Start Menu shortcut", L"Launch MemLess after installation", L"Space required:\r\n~262 KB", L"MemLess has been installed successfully!", L"Welcome to MemLess Setup",
        L"Lightweight Windows memory optimizer & monitor.", L"License Agreement", L"Please review the license terms before installing MemLess.", L"Installation Options", L"Choose the folder and features of MemLess you want to install.", L"Check for updates automatically",
        L"MemLess Update", L"A new version (%s) is available on GitHub!\n\nOpen the download page now?", L"Freed %s (%lu%% -> %lu%%)", L"Memory flush completed.", L"Reset all settings to defaults?", L"%d min.",
        L"Check for updates", L"You are using the latest version.", L"Could not check for updates.", L"This wizard will install MemLess v1.0.0 on your computer.\r\n\r\nChoose your preferred language and destination folder below, then click Install.", L"Installation Complete", L"MemLess has been installed on your computer.",
        L"Thank you for downloading and installing MemLess!\r\n\r\nMemLess is ready to keep your Windows memory fast and clean.", L"Open MemLess", L"Auto-start MemLess after booting", L"Finish", L"Installing MemLess", L"Please wait while MemLess is being installed.",
        L"Stopping running MemLess instances...", L"Extracting program files...", L"Configuring settings & uninstaller...", L"Finalizing installation...", L"Uninstall MemLess", L"Uninstall MemLess from your computer?",
        L"MemLess has been uninstalled.", L"Theme:", L"Light", L"Dark"
    },
    /* 1: Arabic */
    {
        L"&إجراء", L"&مراقبة", L"&إعدادات", L"&مساعدة", L"&تحرير الذاكرة", L"&خروج",
        L"&حول MemLess", L"تحرير الذاكرة", L"\x25BE تفاصيل الذاكرة", L"\x25B8 تفاصيل الذاكرة", L"تجمع الذاكرة", L"مستخدم",
        L"متاح", L"الحمل", L"الذاكرة الفعلية", L"ملف الصفحة", L"الذاكرة الملتزمة", L"ذاكرة النظام المؤقتة",
        L"نواة مقسمة", L"نواة غير مقسمة", L"&فتح MemLess", L"مناطق التنظيف", L"تنظيف عند تجاوز", L"تنظيف كل",
        L"&إعدادات...", L"معطل", L"التنظيف", L"تنظيف تلقائي", L"عام", L"شريط النظام",
        L"حول", L"إعادة ضبط", L"رجوع", L"المناطق", L"استثناء العمليات", L"تنظيف تلقائي",
        L"تنظيف فوق (%)", L"تنظيف كل (دقيقة)", L"إيقاف عند ملء الشاشة", L"اختصار", L"تنظيف:", L"عام",
        L"البدء مع ويندوز", L"تشغيل كمسؤول", L"البدء مصغراً", L"تأكيد قبل التنظيف", L"دائماً في المقدمة", L"إشعارات الشريط",
        L"اللغة:", L"الأيقونة والألوان", L"نمط الأيقونة:", L"مربع صلب", L"نص شفاف", L"خط النص:",
        L"اللون العادي:", L"تحذير (%):", L"حرج (%):", L"نقرات الفأرة", L"النقر الأيسر:", L"النقر الأوسط:",
        L"مثال: obs64.exe; game.exe", L"فتح / إخفاء", L"تحرير الذاكرة", L"لا شيء", L"الإعدادات والمعلومات", L"* يتطلب صلاحيات المسؤول.\n\nيتم طلب الصلاحيات تلقائياً عند الحاجة.",
        L"فتح MemLess.ini", L"حول MemLess", L"MemLess v1.0.0\nاستهلاك أقل للذاكرة، أداء أعلى\n\nأداة خفيفة لمراقبة وتنظيف الذاكرة\nمتوافقة مع Windows 7 SP1 - Windows 11", L"لم يتم تحديد أي مناطق ذاكرة في الإعدادات.", L"هل تريد تنظيف مناطق الذاكرة المحددة الآن؟", L"التالي >",
        L"تثبيت", L"إلغاء", L"أوافق على شروط اتفاقية الترخيص", L"مجلد التثبيت:", L"استعراض...", L"اختر خيارات التثبيت:",
        L"إنشاء اختصار على سطح المكتب", L"إنشاء اختصار في قائمة ابدأ", L"تشغيل MemLess بعد التثبيت", L"المساحة المطلوبة:\r\n~262 KB", L"تم تثبيت MemLess بنجاح!", L"مرحباً بك في مثبت MemLess",
        L"محسن ومراقب ذاكرة خفيف لنظام ويندوز.", L"اتفاقية الترخيص", L"يرجى مراجعة شروط الترخيص قبل تثبيت MemLess.", L"خيارات التثبيت", L"اختر المجلد والميزات التي تريد تثبيتها.", L"التحقق من التحديثات تلقائياً",
        L"تحديث MemLess", L"يتوفر إصدار جديد (%s) على GitHub!\n\nهل تريد فتح صفحة التنزيل الآن؟", L"تم تحرير %s (%lu%% -> %lu%%)", L"اكتمل تنظيف الذاكرة.", L"إعادة ضبط جميع الإعدادات إلى الافتراضية؟", L"%d د",
        L"التحقق من التحديثات", L"أنت تستخدم أحدث إصدار.", L"تعذر التحقق من التحديثات.", L"سيقوم هذا المعالج بتثبيت MemLess v1.0.0 على جهازك.\r\n\r\nاختر اللغة ومجلد التثبيت ثم انقر على تثبيت.", L"اكتمل التثبيت", L"تم تثبيت MemLess على جهازك.",
        L"شكراً لتحميل وتثبيت MemLess!\r\n\r\nالبرنامج جاهز للحفاظ على سرعة ونظافة ذاكرة ويندوز.", L"فتح MemLess", L"تشغيل MemLess تلقائياً عند بدء النظام", L"إنهاء", L"تثبيت MemLess", L"يرجى الانتظار أثناء تثبيت MemLess.",
        L"إيقاف نسخ MemLess قيد التشغيل...", L"استخراج ملفات البرنامج...", L"تهيئة الإعدادات وإلغاء التثبيت...", L"إنهاء التثبيت...", L"إزالة تثبيت MemLess", L"هل تريد إزالة تثبيت MemLess من جهازك؟",
        L"تمت إزالة تثبيت MemLess.", L"السمة:", L"فاتح", L"داكن"
    },
    /* 2: Bulgarian */
    {
        L"&Действие", L"&Монитор", L"&Настройки", L"&Помощ", L"&Освободи RAM", L"&Изход",
        L"&Относно MemLess", L"Освободи RAM", L"\x25BE Детайли за паметта", L"\x25B8 Детайли за паметта", L"Пул памет", L"Използвана",
        L"Свободна", L"Натоварване", L"Физическа RAM", L"Файл за страници", L"Заделена памет", L"Системен кеш",
        L"Странирано ядро", L"Нестранирано ядро", L"&Отвори MemLess", L"Зони за чистене", L"Чисти над", L"Чисти на всеки",
        L"&Настройки...", L"Изключено", L"Почистване", L"Автоматично", L"Общи", L"Трей",
        L"Относно", L"Нулиране", L"Назад", L"Зони", L"Изключени процеси", L"Авто-почистване",
        L"Чисти над (%)", L"Чисти на (мин)", L"Пауза на цял екран", L"Клавишна комбинация", L"Чисти:", L"Общи",
        L"Старт с Windows", L"Старт като Админ", L"Старт минимизиран", L"Потвърди преди чистене", L"Винаги отгоре", L"Известия в трея",
        L"Език:", L"Икона и цветове", L"Стил на икона:", L"Плътен фон", L"Прозрачен текст", L"Шрифт:",
        L"Нормален цвят:", L"Предупреждение (%):", L"Критично (%):", L"Кликове с мишка", L"Ляв клик:", L"Среден клик:",
        L"Пример: obs64.exe; game.exe", L"Отвори / Скрий", L"Освободи RAM", L"Нищо", L"Конфигурация и инфо", L"* Изисква права на администратор.\n\nАвтоматично иска UAC при нужда.",
        L"Отвори MemLess.ini", L"Относно MemLess", L"MemLess v1.0.0\nПо-малко памет, повече производителност\n\nЛек инструмент за памет\nСъвместим с Windows 7 SP1 - Windows 11", L"Няма избрани зони за памет.", L"Изчистване на избраните зони сега?", L"Напред >",
        L"Инсталирай", L"Отказ", L"Приемам условията на лиценза", L"Папка:", L"Преглед...", L"Изберете опции:",
        L"Пряк път на работния плот", L"Пряк път в меню Старт", L"Стартирай MemLess след инсталация", L"Необходимо място:\r\n~262 KB", L"MemLess е инсталиран успешно!", L"Добре дошли в MemLess",
        L"Лек оптимизатор и монитор на паметта за Windows.", L"Лицензно споразумение", L"Прегледайте лиценза преди инсталиране.", L"Опции за инсталация", L"Изберете папка и компоненти за инсталиране.", L"Автоматична проверка за обновления",
        L"Обновление на MemLess", L"Налична е нова версия (%s) в GitHub!\n\nДа се отвори ли страницата за изтегляне?", L"Освободени %s (%lu%% -> %lu%%)", L"Почистването завърши.", L"Нулиране на всички настройки?", L"%d мин.",
        L"Провери за обновления", L"Използвате най-новата версия.", L"Неуспешна проверка за обновления.", L"Този помощник ще инсталира MemLess v1.0.0.\r\n\r\nИзберете език и папка, след което натиснете Инсталирай.", L"Инсталацията завърши", L"MemLess беше инсталиран успешно.",
        L"Благодарим ви, че изтеглихте и инсталирахте MemLess!\r\n\r\nMemLess е готов да поддържа паметта ви бърза и чиста.", L"Отвори MemLess", L"Автоматично стартиране с Windows", L"Готово", L"Инсталиране на MemLess", L"Моля, изчакайте докато MemLess се инсталира.",
        L"Спиране на работещи процеси MemLess...", L"Извличане на файловете...", L"Конфигуриране на настройките...", L"Завършване на инсталацията...", L"Деинсталиране на MemLess", L"Да се деинсталира ли MemLess от компютъра?",
        L"MemLess беше деинсталиран.", L"Тема:", L"Светла", L"Тъмна"
    },
    /* 3: Catalan */
    {
        L"&Acció", L"&Monitor", L"&Configuració", L"&Ajuda", L"&Alliberar RAM", L"&Surt",
        L"&Quant a MemLess", L"Alliberar RAM", L"\x25BE Detalls de memòria", L"\x25B8 Detalls de memòria", L"Memòria", L"Usada",
        L"Lliure", L"Càrrega", L"RAM física", L"Fitxer de paginació", L"Memòria confirmada", L"Memòria cau sistema",
        L"Nucli paginat", L"Nucli no paginat", L"&Obre MemLess", L"Àrees a netejar", L"Neteja per sobre de", L"Neteja cada",
        L"&Configuració...", L"Desactivat", L"Neteja", L"Auto-neteja", L"General", L"Safata",
        L"Quant a", L"Reinicia", L"Enrere", L"Regions", L"Exclou processos", L"Auto-neteja",
        L"Neteja > (%)", L"Neteja cada (min)", L"Pausa en pantalla completa", L"Drecera", L"Neteja:", L"General",
        L"Inicia amb Windows", L"Executa com a Admin", L"Inicia minimitzat", L"Confirma abans", L"Sempre visible", L"Notificacions",
        L"Idioma:", L"Icona i colors", L"Estil d'icona:", L"Caixa sòlida", L"Text transparent", L"Font del text:",
        L"Color normal:", L"Avís (%):", L"Crític (%):", L"Clics del ratolí", L"Clic esquerre:", L"Clic central:",
        L"Exemple: obs64.exe; game.exe", L"Obre / Amaga", L"Alliberar RAM", L"Res", L"Configuració i info", L"* Requereix privilegis d'administrador.\n\nS'eleva via UAC quan cal.",
        L"Obre MemLess.ini", L"Quant a MemLess", L"MemLess v1.0.0\nMenys memòria, més rendiment\n\nUtilitat nativa Win32 per a Windows 7 SP1 - Windows 11", L"No hi ha regions seleccionades.", L"Netejar les regions ara?", L"Següent >",
        L"Instal·la", L"Cancel·la", L"Accepto els termes de la llicència", L"Carpeta de destí:", L"Navega...", L"Seleccioneu opcions:",
        L"Drecera a l'escriptori", L"Drecera al menú Inici", L"Executa MemLess en acabar", L"Espai necessari:\r\n~262 KB", L"MemLess s'ha instal·lat correctament!", L"Benvingut a MemLess",
        L"Optimitzador i monitor lleuger per a Windows.", L"Acord de llicència", L"Reviseu la llicència abans d'instal·lar.", L"Opcions d'instal·lació", L"Trieu la carpeta i les opcions d'instal·lació.", L"Comprova actualitzacions automàticament",
        L"Actualització de MemLess", L"Hi ha una nova versió (%s) a GitHub!\n\nVoleu obrir la pàgina de descàrrega?", L"Alliberat %s (%lu%% -> %lu%%)", L"Neteja de memòria completada.", L"Reiniciar totes les opcions?", L"%d min.",
        L"Cerca actualitzacions", L"Teniu la darrera versió.", L"No s'han pogut cercar actualitzacions.", L"Aquest assistent instal·larà MemLess v1.0.0.\r\n\r\nTrieu l'idioma i la carpeta de destí i feu clic a Instal·la.", L"Instal·lació completada", L"MemLess s'ha instal·lat al vostre equip.",
        L"Gràcies per descarregar i instal·lar MemLess!\r\n\r\nMemLess ja està llest per optimitzar la memòria.", L"Obre MemLess", L"Inicia automàticament en arrencar", L"Finalitza", L"Instal·lant MemLess", L"Espereu mentre s'instal·la MemLess.",
        L"Aturant instàncies en execució...", L"Extraient els fitxers...", L"Configurant opcions i desinstal·lador...", L"Finalitzant la instal·lació...", L"Desinstal·la MemLess", L"Voleu desinstal·lar MemLess de l'equip?",
        L"MemLess s'ha desinstal·lat.", L"Tema:", L"Clar", L"Fosc"
    },
    /* 4: Chinese (Simplified) */
    {
        L"操作(&A)", L"监控(&M)", L"设置(&S)", L"帮助(&H)", L"释放内存(&L)", L"退出(&X)",
        L"关于 MemLess(&A)", L"释放内存", L"\x25BE 内存详情", L"\x25B8 内存详情", L"内存池", L"已用",
        L"可用", L"负载", L"物理内存", L"页面文件", L"提交内存", L"系统缓存",
        L"内核分页", L"内核非分页", L"打开 MemLess(&O)", L"清理区域", L"超过此值清理", L"定时清理",
        L"设置(&S)...", L"已禁用", L"清理", L"自动清理", L"常规", L"托盘",
        L"关于", L"重置", L"返回", L"清理区域", L"排除进程", L"自动清理",
        L"超过 (%) 时清理", L"每隔 (分钟) 清理", L"全屏时暂停", L"热键", L"清理:", L"常规",
        L"开机自启动", L"以管理员运行 (跳过 UAC)", L"启动时最小化", L"清理前确认", L"窗口置顶", L"托盘通知",
        L"语言:", L"图标与颜色", L"图标样式:", L"实心方块", L"透明文本", L"字体:",
        L"正常颜色:", L"警告 (%):", L"严重 (%):", L"鼠标点击", L"左键:", L"中键:",
        L"示例: obs64.exe; game.exe", L"打开 / 隐藏", L"释放内存", L"无操作", L"配置与信息", L"* 需要管理员权限。\n\n需要时将通过 UAC 自动提权。",
        L"打开 MemLess.ini", L"关于 MemLess", L"MemLess v1.0.0\n更少内存占用，更高性能\n\n轻量级原生 Win32 内存监控与清理工具\n兼容 Windows 7 SP1 - Windows 11", L"未在设置中选择任何内存区域。", L"立即清理选定的内存区域？", L"下一步 >",
        L"安装", L"取消", L"我接受许可协议中的条款", L"目标文件夹:", L"浏览...", L"选择安装选项:",
        L"创建桌面快捷方式", L"创建开始菜单快捷方式", L"安装完成后启动 MemLess", L"所需空间:\r\n~262 KB", L"MemLess 已成功安装！", L"欢迎使用 MemLess 安装向导",
        L"轻量级 Windows 内存优化与监控工具。", L"许可协议", L"安装前请仔细阅读许可协议条款。", L"安装选项", L"选择安装目录和要安装的组件。", L"自动检查更新",
        L"MemLess 更新", L"GitHub 上有新版本 (%s) 可用！\n\n是否立即打开下载页面？", L"已释放 %s (%lu%% -> %lu%%)", L"内存清理完成。", L"确定将所有设置恢复为默认？", L"%d 分钟",
        L"检查更新", L"当前已是最新版本。", L"无法检查更新。", L"本向导将在您的计算机上安装 MemLess v1.0.0。\r\n\r\n请选择语言和目标文件夹，然后点击安装。", L"安装完成", L"MemLess 已安装到您的计算机。",
        L"感谢您下载并安装 MemLess！\r\n\r\nMemLess 已准备就绪，让您的 Windows 内存保持快速与整洁。", L"打开 MemLess", L"开机后自动启动 MemLess", L"完成", L"正在安装 MemLess", L"请稍候，正在安装 MemLess。",
        L"正在结束运行中的 MemLess 进程...", L"正在解压程序文件...", L"正在配置设置与卸载程序...", L"正在完成安装...", L"卸载 MemLess", L"确定要从计算机卸载 MemLess 吗？",
        L"MemLess 已成功卸载。", L"主题:", L"浅色", L"深色"
    },
    /* 5: Chinese (Traditional) */
    {
        L"操作(&A)", L"監控(&M)", L"設定(&S)", L"說明(&H)", L"釋放記憶體(&L)", L"結束(&X)",
        L"關於 MemLess(&A)", L"釋放記憶體", L"\x25BE 記憶體詳情", L"\x25B8 記憶體詳情", L"記憶體集區", L"已使用",
        L"可用", L"負載", L"實體記憶體", L"分頁檔", L"認可記憶體", L"系統快取",
        L"核心分頁", L"核心非分頁", L"開啟 MemLess(&O)", L"清理區域", L"超過此值清理", L"定時清理",
        L"設定(&S)...", L"已停用", L"清理", L"自動清理", L"一般", L"系統匣",
        L"關於", L"重設", L"返回", L"清理區域", L"排除處理程序", L"自動清理",
        L"超過 (%) 時清理", L"每隔 (分鐘) 清理", L"全螢幕時暫停", L"快捷鍵", L"清理:", L"一般",
        L"開機自動啟動", L"以系統管理員執行", L"啟動時最小化", L"清理前確認", L"視窗最上層顯示", L"系統匣通知",
        L"語言:", L"圖示與色彩", L"圖示樣式:", L"實心方塊", L"透明文字", L"字型:",
        L"正常色彩:", L"警告 (%):", L"嚴重 (%):", L"滑鼠點擊", L"左鍵:", L"中鍵:",
        L"範例: obs64.exe; game.exe", L"開啟 / 隱藏", L"釋放記憶體", L"無動作", L"設定與資訊", L"* 需要系統管理員權限。\n\n必要時將透過 UAC 自動提升權限。",
        L"開啟 MemLess.ini", L"關於 MemLess", L"MemLess v1.0.0\n更少記憶體佔用，更高系統效能\n\n輕量級原生 Win32 記憶體工具\n支援 Windows 7 SP1 - Windows 11", L"尚未在設定中選擇任何記憶體區域。", L"立即清理選定的記憶體區域？", L"下一步 >",
        L"安裝", L"取消", L"我接受授權合約條款", L"目標資料夾:", L"瀏覽...", L"選擇安裝選項:",
        L"建立桌面捷徑", L"建立開始功能表捷徑", L"安裝完成後啟動 MemLess", L"所需空間:\r\n~262 KB", L"MemLess 安裝完成！", L"歡迎使用 MemLess 安裝精靈",
        L"輕量級 Windows 記憶體優化與監控工具。", L"授權合約", L"安裝前請檢閱授權條款。", L"安裝選項", L"選擇安裝資料夾與功能項目。", L"自動檢查更新",
        L"MemLess 更新", L"GitHub 上有新版本 (%s) 可用！\n\n是否立即開啟下載頁面？", L"已釋放 %s (%lu%% -> %lu%%)", L"記憶體清理完成。", L"確定將所有設定重設為預設值？", L"%d 分鐘",
        L"檢查更新", L"目前已是最新版本。", L"無法檢查更新。", L"此精靈將在您的電腦上安裝 MemLess v1.0.0。\r\n\r\n請選擇語言與目標資料夾，然後按一下安裝。", L"安裝完成", L"MemLess 已安裝至您的電腦。",
        L"感謝您下載並安裝 MemLess！\r\n\r\nMemLess 已準備就緒，讓您的 Windows 記憶體保持流暢。", L"開啟 MemLess", L"開機後自動啟動 MemLess", L"完成", L"正在安裝 MemLess", L"請稍候，正在安裝 MemLess。",
        L"正在結束執行中的 MemLess 處理程序...", L"正在解壓縮程式檔案...", L"正在設定偏好與解除安裝程式...", L"正在完成安裝...", L"解除安裝 MemLess", L"確定要從電腦解除安裝 MemLess 嗎？",
        L"MemLess 已成功解除安裝。", L"主題:", L"淺色", L"深色"
    },
    /* 6: Czech */
    {
        L"&Akce", L"&Monitor", L"&Nastavení", L"&Nápověda", L"&Uvolnit RAM", L"&Konec",
        L"&O aplikaci MemLess", L"Uvolnit RAM", L"\x25BE Detaily paměti", L"\x25B8 Detaily paměti", L"Paměťový fond", L"Využito",
        L"Volno", L"Zatížení", L"Fyzická RAM", L"Stránkovací soubor", L"Potvrzená paměť", L"Systémová mezipaměť",
        L"Stránkované jádro", L"Nestránkované jádro", L"&Otevřít MemLess", L"Vyčistit oblasti", L"Čistit nad", L"Čistit každých",
        L"&Nastavení...", L"Vypnuto", L"Čištění", L"Automaticky", L"Obecné", L"Lišta",
        L"O aplikaci", L"Obnovit", L"Zpět", L"Oblasti", L"Vyloučit procesy", L"Automatické čištění",
        L"Čistit nad (%)", L"Čistit každých (min)", L"Pozastavit na celé obrazovce", L"Klávesová zkratka", L"Čistit:", L"Obecné",
        L"Spustit s Windows", L"Spustit jako správce", L"Spustit minimalizovaně", L"Potvrdit před čištěním", L"Vždy navrchu", L"Oznámení v liště",
        L"Jazyk:", L"Ikona a barvy", L"Styl ikony:", L"Plný box", L"Průhledný text", L"Písmo textu:",
        L"Normální barva:", L"Varování (%):", L"Kritické (%):", L"Kliknutí myší", L"Levé kliknutí:", L"Prostřední kliknutí:",
        L"Příklad: obs64.exe; game.exe", L"Otevřít / Skrýt", L"Uvolnit RAM", L"Nic", L"Konfigurace a info", L"* Vyžaduje práva správce.\n\nV případě potřeby zvýší práva přes UAC.",
        L"Otevřít MemLess.ini", L"O aplikaci MemLess", L"MemLess v1.0.0\nMéně paměti, vyšší výkon\n\nLehký nativní Win32 nástroj pro Windows 7 SP1 - Windows 11", L"V nastavení nejsou vybrány žádné oblasti paměti.", L"Vyčistit vybrané oblasti paměti nyní?", L"Další >",
        L"Instalovat", L"Zrušit", L"Přijímám podmínky licenční smlouvy", L"Cílová složka:", L"Procházet...", L"Vyberte možnosti instalace:",
        L"Vytvořit zástupce na ploše", L"Vytvořit zástupce v nabídce Start", L"Spustit MemLess po instalaci", L"Potřebné místo:\r\n~262 KB", L"MemLess byl úspěšně nainstalován!", L"Vítejte v instalaci MemLess",
        L"Lehký optimalizátor a monitor paměti pro Windows.", L"Licenční smlouva", L"Před instalací si prosím přečtěte licenční podmínky.", L"Možnosti instalace", L"Zvolte složku a součásti k instalaci.", L"Automaticky kontrolovat aktualizace",
        L"Aktualizace MemLess", L"Na GitHubu je dostupná nová verze (%s)!\n\nOtevřít stránku ke stažení?", L"Uvolněno %s (%lu%% -> %lu%%)", L"Čištění paměti dokončeno.", L"Obnovit všechna nastavení?", L"%d min.",
        L"Zkontrolovat aktualizace", L"Používáte nejnovější verzi.", L"Nepodařilo se zkontrolovat aktualizace.", L"Tento průvodce nainstaluje MemLess v1.0.0.\r\n\r\nZvolte jazyk a cílovou složku a klikněte na Instalovat.", L"Instalace dokončena", L"MemLess byl úspěšně nainstalován.",
        L"Děkujeme za stažení a instalaci MemLess!\r\n\r\nMemLess je připraven udržovat vaši paměť čistou.", L"Otevřít MemLess", L"Automaticky spustit po startu", L"Dokončit", L"Instalace MemLess", L"Počkejte prosím, MemLess se instaluje.",
        L"Ukončování běžících procesů MemLess...", L"Rozbalování souborů programu...", L"Konfigurace nastavení a odinstalace...", L"Dokončování instalace...", L"Odinstalovat MemLess", L"Odinstalovat MemLess z počítače?",
        L"MemLess byl odinstalován.", L"Motiv:", L"Světlý", L"Tmavý"
    },
    /* 7: Dutch */
    {
        L"&Actie", L"&Monitor", L"&Instellingen", L"&Help", L"&Minder Geheugen", L"&Afsluiten",
        L"&Over MemLess", L"Minder Geheugen", L"\x25BE Geheugendetails", L"\x25B8 Geheugendetails", L"Geheugenpool", L"Gebruikt",
        L"Vrij", L"Belasting", L"Fysiek RAM", L"Wisselbestand", L"Toegewezen", L"Systeemcache",
        L"Kernel gepagineerd", L"Kernel niet-gepagineerd", L"&Open MemLess", L"Opschoongebieden", L"Opschonen boven", L"Opschonen elke",
        L"&Instellingen...", L"Uitgeschakeld", L"Opschonen", L"Automatisch", L"Algemeen", L"Systeemvak",
        L"Over", L"Herstellen", L"Terug", L"Gebieden", L"Processen uitsluiten", L"Automatisch opschonen",
        L"Opschonen boven (%)", L"Elke (min) opschonen", L"Pauzeren bij volledig scherm", L"Sneltoets", L"Opschonen:", L"Algemeen",
        L"Starten met Windows", L"Als Admin uitvoeren", L"Geminimaliseerd starten", L"Bevestigen voor opschonen", L"Altijd op voorgrond", L"Systeemvakmeldingen",
        L"Taal:", L"Pictogram && Kleuren", L"Stijl pictogram:", L"Effen vak", L"Transparante tekst", L"Tekstlettertype:",
        L"Normale kleur:", L"Waarschuwing (%):", L"Kritiek (%):", L"Muisklikken", L"Linkermuisklik:", L"Middelste klik:",
        L"Bijvoorbeeld: obs64.exe; game.exe", L"Openen / Verbergen", L"Minder geheugen", L"Niets doen", L"Config && Info", L"* Vereist beheerdersrechten.\n\nVraagt indien nodig automatisch UAC aan.",
        L"Open MemLess.ini", L"Over MemLess", L"MemLess v1.0.0\nMinder geheugengebruik, betere prestaties\n\nLichtgewicht Win32 geheugentool voor Windows 7 SP1 - Windows 11", L"Geen geheugengebieden geselecteerd in Instellingen.", L"Geselecteerde geheugengebieden nu opschonen?", L"Volgende >",
        L"Installeren", L"Annuleren", L"Ik ga akkoord met de licentieovereenkomst", L"Doelmap:", L"Bladeren...", L"Kies installatieopties:",
        L"Bureaubladsnelkoppeling maken", L"Startmenusnelkoppeling maken", L"MemLess starten na installatie", L"Benodigde ruimte:\r\n~262 KB", L"MemLess is succesvol geïnstalleerd!", L"Welkom bij MemLess Setup",
        L"Lichtgewicht Windows geheugenoptimalisatie & monitor.", L"Licentieovereenkomst", L"Lees de licentievoorwaarden voordat u installeert.", L"Installatieopties", L"Kies de map en onderdelen die u wilt installeren.", L"Automatisch controleren op updates",
        L"MemLess Update", L"Er is een nieuwe versie (%s) beschikbaar op GitHub!\n\nNu de downloadpagina openen?", L"%s vrijgemaakt (%lu%% -> %lu%%)", L"Geheugen opschonen voltooid.", L"Alle instellingen herstellen?", L"%d min.",
        L"Controleren op updates", L"U gebruikt de nieuwste versie.", L"Kan niet controleren op updates.", L"Deze wizard installeert MemLess v1.0.0.\r\n\r\nKies uw taal en doelmap en klik op Installeren.", L"Installatie voltooid", L"MemLess is op uw computer geïnstalleerd.",
        L"Bedankt voor het downloaden en installeren van MemLess!\r\n\r\nMemLess is klaar om uw Windows-geheugen snel en schoon te houden.", L"MemLess openen", L"Automatisch starten na opstarten", L"Voltooien", L"MemLess installeren", L"Een moment geduld terwijl MemLess wordt geïnstalleerd.",
        L"Actieve MemLess-processen stoppen...", L"Programmabestanden uitpakken...", L"Instellingen en uninstaller configureren...", L"Installatie voltooien...", L"MemLess verwijderen", L"MemLess van uw computer verwijderen?",
        L"MemLess is verwijderd.", L"Thema:", L"Licht", L"Donker"
    },
    /* 8: French */
    {
        L"&Action", L"&Moniteur", L"&Paramètres", L"&Aide", L"&Libérer RAM", L"&Quitter",
        L"&À propos de MemLess", L"Libérer RAM", L"\x25BE Détails mémoire", L"\x25B8 Détails mémoire", L"Zone mémoire", L"Utilisé",
        L"Libre", L"Charge", L"RAM physique", L"Fichier d'échange", L"Mémoire validée", L"Cache système",
        L"Noyau paginé", L"Noyau non paginé", L"&Ouvrir MemLess", L"Zones à nettoyer", L"Nettoyer au-dessus de", L"Nettoyer toutes les",
        L"&Paramètres...", L"Désactivé", L"Nettoyage", L"Automatique", L"Général", L"Zone de notif.",
        L"À propos", L"Réinitialiser", L"Retour", L"Régions", L"Exclure des processus", L"Nettoyage auto",
        L"Nettoyer si > (%)", L"Nettoyer chaque (min)", L"Pause en plein écran", L"Raccourci", L"Nettoyer :", L"Général",
        L"Démarrer avec Windows", L"Exécuter en Admin", L"Démarrer réduit", L"Confirmer avant nettoyage", L"Toujours au premier plan", L"Notifications",
        L"Langue :", L"Icône && Couleurs", L"Style d'icône :", L"Boîte pleine", L"Texte transparent", L"Police :",
        L"Couleur normale :", L"Alerte (%) :", L"Critique (%) :", L"Clics souris", L"Clic gauche :", L"Clic milieu :",
        L"Exemple : obs64.exe; game.exe", L"Ouvrir / Masquer", L"Libérer RAM", L"Ne rien faire", L"Config && Info", L"* Nécessite les droits administrateur.\n\nÉlévation UAC automatique si besoin.",
        L"Ouvrir MemLess.ini", L"À propos de MemLess", L"MemLess v1.0.0\nMoins de mémoire, plus de performance\n\nUtilitaire Win32 léger pour Windows 7 SP1 - Windows 11", L"Aucune région mémoire sélectionnée.", L"Nettoyer les régions sélectionnées maintenant ?", L"Suivant >",
        L"Installer", L"Annuler", L"J'accepte les termes du contrat de licence", L"Dossier de destination :", L"Parcourir...", L"Choisir les options :",
        L"Raccourci sur le Bureau", L"Raccourci menu Démarrer", L"Lancer MemLess après installation", L"Espace requis :\r\n~262 KB", L"MemLess a été installé avec succès !", L"Bienvenue dans MemLess",
        L"Optimiseur et moniteur mémoire léger pour Windows.", L"Contrat de licence", L"Veuillez lire la licence avant d'installer MemLess.", L"Options d'installation", L"Choisissez le dossier et les options d'installation.", L"Vérifier les mises à jour automatiquement",
        L"Mise à jour MemLess", L"Une nouvelle version (%s) est disponible sur GitHub !\n\nOuvrir la page de téléchargement ?", L"%s libérés (%lu%% -> %lu%%)", L"Nettoyage de la mémoire terminé.", L"Réinitialiser tous les paramètres ?", L"%d min.",
        L"Vérifier les mises à jour", L"Vous utilisez la dernière version.", L"Impossible de vérifier les mises à jour.", L"Cet assistant va installer MemLess v1.0.0.\r\n\r\nChoisissez la langue et le dossier, puis cliquez sur Installer.", L"Installation terminée", L"MemLess a été installé sur votre ordinateur.",
        L"Merci d'avoir téléchargé et installé MemLess !\r\n\r\nMemLess est prêt à garder votre mémoire Windows rapide et propre.", L"Ouvrir MemLess", L"Démarrer automatiquement au démarrage", L"Terminer", L"Installation de MemLess", L"Veuillez patienter pendant l'installation de MemLess.",
        L"Arrêt des instances MemLess actives...", L"Extraction des fichiers du programme...", L"Configuration des paramètres...", L"Finalisation de l'installation...", L"Désinstaller MemLess", L"Désinstaller MemLess de votre ordinateur ?",
        L"MemLess a été désinstallé.", L"Thème :", L"Clair", L"Sombre"
    },
    /* 9: German */
    {
        L"&Aktion", L"&Monitor", L"&Einstellungen", L"&Hilfe", L"&RAM leeren", L"&Beenden",
        L"&Über MemLess", L"RAM leeren", L"\x25BE Speicherdetails", L"\x25B8 Speicherdetails", L"Speicherpool", L"Belegt",
        L"Frei", L"Last", L"Physischer RAM", L"Auslagerungsdatei", L"Zugesichert", L"Systemcache",
        L"Kernel ausgelagert", L"Kernel nicht ausgel.", L"&MemLess öffnen", L"Bereiche", L"Leeren ab", L"Leeren alle",
        L"&Einstellungen...", L"Deaktiviert", L"Bereinigung", L"Automatik", L"Allgemein", L"Infobereich",
        L"Über", L"Zurücksetzen", L"Zurück", L"Bereiche", L"Prozesse ausschließen", L"Auto-Bereinigung",
        L"Leeren über (%)", L"Leeren alle (Min.)", L"Bei Vollbild pausieren", L"Hotkey", L"Leeren:", L"Allgemein",
        L"Mit Windows starten", L"Als Admin (ohne UAC)", L"Minimiert starten", L"Vor Bereinigung fragen", L"Immer im Vordergrund", L"Tray-Benachrichtigungen",
        L"Sprache:", L"Symbol && Farben", L"Symbolstil:", L"Gefüllte Box", L"Transparenter Text", L"Schriftart:",
        L"Normale Farbe:", L"Warnung (%):", L"Kritisch (%):", L"Mausklicks", L"Linksklick:", L"Mittelklick:",
        L"Beispiel: obs64.exe; game.exe", L"Öffnen / Ausblenden", L"RAM leeren", L"Nichts tun", L"Konfig && Info", L"* Erfordert Administratorrechte.\n\nFordert bei Bedarf automatisch UAC an.",
        L"MemLess.ini öffnen", L"Über MemLess", L"MemLess v1.0.0\nWeniger RAM-Nutzung, mehr Leistung\n\nLeichtes Win32-Tool für Windows 7 SP1 - Windows 11", L"Keine Speicherbereiche ausgewählt.", L"Ausgewählte Speicherbereiche jetzt leeren?", L"Weiter >",
        L"Installieren", L"Abbrechen", L"Ich akzeptiere die Lizenzbedingungen", L"Zielordner:", L"Durchsuchen...", L"Installationsoptionen:",
        L"Desktop-Verknüpfung erstellen", L"Startmenü-Verknüpfung erstellen", L"MemLess nach Installation starten", L"Speicherbedarf:\r\n~262 KB", L"MemLess wurde erfolgreich installiert!", L"Willkommen bei MemLess",
        L"Leichter Windows-Speicheroptimierer & Monitor.", L"Lizenzvertrag", L"Bitte lesen Sie die Lizenzbedingungen vor der Installation.", L"Installationsoptionen", L"Wählen Sie Zielordner und gewünschte Optionen.", L"Automatisch nach Updates suchen",
        L"MemLess-Update", L"Eine neue Version (%s) ist auf GitHub verfügbar!\n\nDownload-Seite jetzt öffnen?", L"%s freigegeben (%lu%% -> %lu%%)", L"Speicherbereinigung abgeschlossen.", L"Alle Einstellungen zurücksetzen?", L"%d Min.",
        L"Nach Updates suchen", L"Sie verwenden die neueste Version.", L"Update-Prüfung fehlgeschlagen.", L"Dieser Assistent installiert MemLess v1.0.0.\r\n\r\nWählen Sie Sprache und Zielordner und klicken Sie auf Installieren.", L"Installation abgeschlossen", L"MemLess wurde auf Ihrem PC installiert.",
        L"Vielen Dank für das Herunterladen und Installieren von MemLess!\r\n\r\nMemLess hält Ihren Windows-Speicher jetzt schnell und sauber.", L"MemLess öffnen", L"Nach dem Systemstart automatisch starten", L"Fertigstellen", L"MemLess wird installiert", L"Bitte warten Sie, während MemLess installiert wird.",
        L"Laufende MemLess-Instanzen beenden...", L"Programmdateien werden entpackt...", L"Einstellungen & Deinstallation einrichten...", L"Installation wird abgeschlossen...", L"MemLess deinstallieren", L"MemLess wirklich von Ihrem PC deinstallieren?",
        L"MemLess wurde deinstalliert.", L"Design:", L"Hell", L"Dunkel"
    },
    /* 10: Hebrew */
    {
        L"&פעולה", L"&ניטור", L"&הגדרות", L"&עזרה", L"&נקה זיכרון", L"&יציאה",
        L"&אודות MemLess", L"נקה זיכרון", L"\x25BE פרטי זיכרון", L"\x25B8 פרטי זיכרון", L"מאגר זיכרון", L"בשימוש",
        L"פנוי", L"עומס", L"זיכרון פיזי", L"קובץ החלפה", L"זיכרון מחויב", L"מטמון מערכת",
        L"ליבה מדופדפת", L"ליבה לא מדופדפת", L"&פתח MemLess", L"אזורי ניקוי", L"נקה מעל", L"נקה כל",
        L"&הגדרות...", L"מושבת", L"ניקוי", L"אוטומטי", L"כללי", L"מגש",
        L"אודות", L"איפוס", L"חזרה", L"אזורים", L"החרג תהליכים", L"ניקוי אוטומטי",
        L"נקה מעל (%)", L"נקה כל (דקות)", L"השהה במסך מלא", L"קיצור דרך", L"נקה:", L"כללי",
        L"הפעל עם Windows", L"הפעל כמנהל", L"התחל ממוזער", L"אשר לפני ניקוי", L"תמיד למעלה", L"התראות מגש",
        L"שפה:", L"סמל וצבעים", L"סגנון סמל:", L"תיבה מלאה", L"טקסט שקוף", L"גופן:",
        L"צבע רגיל:", L"אזהרה (%):", L"קריטי (%):", L"לחיצות עכבר", L"לחיצה שמאלית:", L"לחיצה אמצעית:",
        L"דוגמה: obs64.exe; game.exe", L"פתח / הסתר", L"נקה זיכרון", L"אל תעשה דבר", L"הגדרות ומידע", L"* דורש הרשאות מנהל.\n\nמעלה הרשאות UAC בעת הצורך.",
        L"פתח MemLess.ini", L"אודות MemLess", L"MemLess v1.0.0\nפחות זיכרון, יותר ביצועים\n\nכלי ניטור וניקוי זיכרון עבור Windows 7 SP1 - Windows 11", L"לא נבחרו אזורי זיכרון.", L"לנקות את האזורים שנבחרו כעת?", L"הבא >",
        L"התקן", L"ביטול", L"אני מסכים לתנאי הרישיון", L"תיקיית יעד:", L"עיון...", L"בחר אפשרויות התקנה:",
        L"צור קיצור דרך בשולחן העבודה", L"צור קיצור דרך בתפריט התחלה", L"הפעל את MemLess לאחר ההתקנה", L"נפח נדרש:\r\n~262 KB", L"MemLess הותקן בהצלחה!", L"ברוכים הבאים להתקנת MemLess",
        L"כלי קל לניטור ומיטוב זיכרון ב-Windows.", L"הסכם רישיון", L"עיין בתנאי הרישיון לפני ההתקנה.", L"אפשרויות התקנה", L"בחר תיקייה ורכיבים להתקנה.", L"בדוק עדכונים באופן אוטומטי",
        L"עדכון MemLess", L"גרסה חדשה (%s) זמינה ב-GitHub!\n\nלפתוח את דף ההורדה כעת?", L"שוחרר %s (%lu%% -> %lu%%)", L"ניקוי הזיכרון הושלם.", L"לאפס את כל ההגדרות?", L"%d דק'",
        L"בדוק עדכונים", L"אתה משתמש בגרסה העדכנית.", L"בדיקת העדכונים נכשלה.", L"אשף זה יתקין את MemLess v1.0.0.\r\n\r\nבחר שפה ותיקיית יעד ולחץ על התקן.", L"ההתקנה הושלמה", L"MemLess הותקן בהצלחה במחשב שלך.",
        L"תודה שהורדת והתקנת את MemLess!\r\n\r\nMemLess מוכן לשמור על הזיכרון שלך מהיר ונקי.", L"פתח את MemLess", L"הפעל אוטומטית בהפעלת המערכת", L"סיום", L"מתקין את MemLess", L"המתן בזמן ש-MemLess מותקן.",
        L"עוצר תהליכי MemLess פעילים...", L"מחלץ קבצי תוכנית...", L"מגדיר תצורה ומסיר התקנה...", L"מסיים התקנה...", L"הסרת התקנה של MemLess", L"להסיר את MemLess מהמחשב שלך?",
        L"MemLess הוסר בהצלחה.", L"ערכת נושא:", L"בהיר", L"כהה"
    },
    /* 11: Hungarian */
    {
        L"&Művelet", L"&Monitor", L"&Beállítások", L"&Súgó", L"&Memória ürítése", L"&Kilépés",
        L"&Névjegy", L"Memória ürítése", L"\x25BE Memória részletek", L"\x25B8 Memória részletek", L"Memóriaterület", L"Használt",
        L"Szabad", L"Terhelés", L"Fizikai RAM", L"Lapozófájl", L"Lekötött", L"Rendszer cache",
        L"Lapozott kernel", L"Nem lapozott kernel", L"&MemLess megnyitása", L"Területek", L"Tisztítás e felett", L"Tisztítás minden",
        L"&Beállítások...", L"Letiltva", L"Tisztítás", L"Automatikus", L"Általános", L"Tálca",
        L"Névjegy", L"Alaphelyzet", L"Vissza", L"Területek", L"Kizárt folyamatok", L"Auto-tisztítás",
        L"Tisztítás (%) felett", L"Tisztítás (perc) múlva", L"Szünet teljes képernyőnél", L"Gyorsbillentyű", L"Tisztítás:", L"Általános",
        L"Indítás Windows-zal", L"Futtatás rendszergazdaként", L"Indítás kis méretben", L"Megerősítés kérése", L"Mindig felül", L"Tálca értesítések",
        L"Nyelv:", L"Ikon && Színek", L"Ikon stílusa:", L"Teli doboz", L"Átlátszó szöveg", L"Betűtípus:",
        L"Normál szín:", L"Figyelmeztetés (%):", L"Kritikus (%):", L"Egérkattintások", L"Bal kattintás:", L"Középső kattintás:",
        L"Példa: obs64.exe; game.exe", L"Megnyitás / Elrejtés", L"Memória ürítése", L"Semmi", L"Konfig && Infó", L"* Rendszergazdai jog szükséges.\n\nSzükség esetén UAC-t kér.",
        L"MemLess.ini megnyitása", L"MemLess névjegye", L"MemLess v1.0.0\nKevesebb memória, jobb teljesítmény\n\nNatív Win32 memóriakezelő Windows 7 SP1 - Windows 11-hez", L"Nincs kijelölt memóriaterület.", L"Tisztítja a kijelölt területeket most?", L"Tovább >",
        L"Telepítés", L"Mégse", L"Elfogadom a licencszerződés feltételeit", L"Célmappa:", L"Tallózás...", L"Telepítési opciók:",
        L"Asztali parancsikon létrehozása", L"Start menü parancsikon létrehozása", L"MemLess indítása telepítés után", L"Helyigény:\r\n~262 KB", L"A MemLess telepítése sikeres!", L"Üdvözli a MemLess telepítő",
        L"Könnyű Windows memóriaoptimalizáló és monitor.", L"Licencszerződés", L"Telepítés előtt olvassa el a licencfeltételeket.", L"Telepítési beállítások", L"Válassza ki a célmappát és az összetevőket.", L"Frissítések automatikus keresése",
        L"MemLess frissítés", L"Új verzió (%s) érhető el a GitHubon!\n\nMegnyitja a letöltési oldalt?", L"%s felszabadítva (%lu%% -> %lu%%)", L"Memória tisztítása kész.", L"Minden beállítás visszaállítása?", L"%d perc",
        L"Frissítések keresése", L"A legújabb verziót használja.", L"Nem sikerült frissítést keresni.", L"Ez a varázsló telepíti a MemLess v1.0.0 programot.\r\n\r\nVálasszon nyelvet és mappát, majd kattintson a Telepítésre.", L"Telepítés kész", L"A MemLess sikeresen telepítve lett.",
        L"Köszönjük, hogy letöltötte és telepítette a MemLess-t!\r\n\r\nA program készen áll a memória optimalizálására.", L"MemLess megnyitása", L"Automatikus indítás rendszerindításkor", L"Befejezés", L"MemLess telepítése", L"Kis türelmet, a MemLess telepítése folyamatban van.",
        L"Futó MemLess példányok leállítása...", L"Programfájlok kibontása...", L"Beállítások és eltávolító mentése...", L"Telepítés befejezése...", L"MemLess eltávolítása", L"Eltávolítja a MemLess-t a számítógépről?",
        L"A MemLess el lett távolítva.", L"Téma:", L"Világos", L"Sötét"
    },
    /* 12: Indonesian */
    {
        L"&Aksi", L"&Monitor", L"&Pengaturan", L"&Bantuan", L"&Bebaskan RAM", L"&Keluar",
        L"&Tentang MemLess", L"Bebaskan RAM", L"\x25BE Detail Memori", L"\x25B8 Detail Memori", L"Area Memori", L"Terpakai",
        L"Tersedia", L"Beban", L"RAM Fisik", L"Page File", L"Commit Charge", L"Cache Sistem",
        L"Kernel Paged", L"Kernel Non-Paged", L"&Buka MemLess", L"Area pembersihan", L"Bersihkan di atas", L"Bersihkan tiap",
        L"&Pengaturan...", L"Nonaktif", L"Pembersihan", L"Otomatis", L"Umum", L"Tray",
        L"Tentang", L"Reset", L"Kembali", L"Region", L"Kecualikan proses", L"Pembersihan Otomatis",
        L"Bersihkan di atas (%)", L"Bersihkan tiap (mnt)", L"Jeda saat layar penuh", L"Pintasan", L"Bersihkan:", L"Umum",
        L"Mulai bersama Windows", L"Jalankan sbg Admin (tanpa UAC)", L"Mulai diminimalkan", L"Konfirmasi sebelum bersih", L"Selalu di atas", L"Notifikasi tray",
        L"Bahasa:", L"Ikon && Warna", L"Gaya ikon:", L"Kotak penuh", L"Teks transparan", L"Font teks:",
        L"Warna normal:", L"Peringatan (%):", L"Kritis (%):", L"Klik Mouse", L"Klik kiri:", L"Klik tengah:",
        L"Contoh: obs64.exe; game.exe", L"Buka / Sembunyikan", L"Bebaskan RAM", L"Tidak ada", L"Konfigurasi && Info", L"* Memerlukan hak Administrator.\n\nOtomatis meminta UAC saat dibutuhkan.",
        L"Buka MemLess.ini", L"Tentang MemLess", L"MemLess v1.0.0\nHemat Memori, Performa Maksimal\n\nUtilitas Monitor & Pembersih Memori Win32 Ringan\nKompatibel dengan Windows 7 SP1 - Windows 11", L"Tidak ada area memori yang dipilih di Pengaturan.", L"Bersihkan area memori yang dipilih sekarang?", L"Lanjut >",
        L"Pasang", L"Batal", L"Saya menyetujui ketentuan Perjanjian Lisensi", L"Folder Tujuan:", L"Telusuri...", L"Pilih opsi pemasangan:",
        L"Buat pintasan Desktop", L"Buat pintasan Start Menu", L"Jalankan MemLess setelah dipasang", L"Ruang dibutuhkan:\r\n~262 KB", L"MemLess berhasil dipasang!", L"Selamat Datang di Pemasang MemLess",
        L"Pengoptimal & pemantau memori Windows yang ringan.", L"Perjanjian Lisensi", L"Harap tinjau ketentuan lisensi sebelum memasang MemLess.", L"Opsi Pemasangan", L"Pilih folder tujuan dan fitur yang ingin dipasang.", L"Periksa pembaruan secara otomatis",
        L"Pembaruan MemLess", L"Versi baru (%s) tersedia di GitHub!\n\nBuka halaman unduhan sekarang?", L"Dibebaskan %s (%lu%% -> %lu%%)", L"Pembersihan memori selesai.", L"Kembalikan semua pengaturan ke awal?", L"%d mnt.",
        L"Periksa pembaruan", L"Anda sudah menggunakan versi terbaru.", L"Gagal memeriksa pembaruan.", L"Wizard ini akan memasang MemLess v1.0.0 di komputer Anda.\r\n\r\nPilih bahasa dan folder tujuan di bawah ini, lalu klik Pasang.", L"Pemasangan Selesai", L"MemLess telah terpasang di komputer Anda.",
        L"Terima kasih telah mengunduh dan memasang MemLess!\r\n\r\nMemLess siap menjaga memori Windows Anda tetap ringan, cepat, dan optimal.", L"Buka MemLess", L"Jalankan otomatis setelah booting", L"Selesai", L"Memasang MemLess", L"Harap tunggu sementara MemLess sedang dipasang.",
        L"Menghentikan MemLess yang sedang berjalan...", L"Mengekstrak file program...", L"Mengonfigurasi setelan & uninstaller...", L"Menyelesaikan pemasangan...", L"Copot MemLess", L"Hapus MemLess dari komputer Anda?",
        L"MemLess berhasil dihapus.", L"Tema:", L"Terang", L"Gelap"
    },
    /* 13: Italian */
    {
        L"&Azione", L"&Monitor", L"&Impostazioni", L"&Aiuto", L"&Libera RAM", L"&Esci",
        L"&Info su MemLess", L"Libera RAM", L"\x25BE Dettagli memoria", L"\x25B8 Dettagli memoria", L"Area memoria", L"Usata",
        L"Libera", L"Carico", L"RAM fisica", L"File di paging", L"Memoria allocata", L"Cache di sistema",
        L"Kernel paging", L"Kernel non-paging", L"&Apri MemLess", L"Aree da pulire", L"Pulisci sopra", L"Pulisci ogni",
        L"&Impostazioni...", L"Disattivato", L"Pulizia", L"Automatica", L"Generale", L"Tray",
        L"Info", L"Ripristina", L"Indietro", L"Regioni", L"Escludi processi", L"Pulizia automatica",
        L"Pulisci sopra (%)", L"Pulisci ogni (min)", L"Pausa a schermo intero", L"Scorciatoia", L"Pulisci:", L"Generale",
        L"Avvia con Windows", L"Esegui come Admin", L"Avvia ridotto a icona", L"Conferma prima di pulire", L"Sempre in primo piano", L"Notifiche tray",
        L"Lingua:", L"Icona && Colori", L"Stile icona:", L"Riquadro pieno", L"Testo trasparente", L"Carattere:",
        L"Colore normale:", L"Avviso (%):", L"Critico (%):", L"Clic del mouse", L"Clic sinistro:", L"Clic centrale:",
        L"Esempio: obs64.exe; game.exe", L"Apri / Nascondi", L"Libera RAM", L"Nessuna azione", L"Config && Info", L"* Richiede privilegi di amministratore.\n\nEleva tramite UAC quando necessario.",
        L"Apri MemLess.ini", L"Info su MemLess", L"MemLess v1.0.0\nMeno memoria, più prestazioni\n\nUtilità Win32 leggera per Windows 7 SP1 - Windows 11", L"Nessuna regione selezionata.", L"Pulire le regioni selezionate ora?", L"Avanti >",
        L"Installa", L"Annulla", L"Accetto i termini del contratto di licenza", L"Cartella di destinazione:", L"Sfoglia...", L"Seleziona opzioni:",
        L"Crea collegamento sul Desktop", L"Crea collegamento nel menu Start", L"Avvia MemLess dopo l'installazione", L"Spazio richiesto:\r\n~262 KB", L"MemLess installato con successo!", L"Benvenuti in MemLess Setup",
        L"Ottimizzatore e monitor memoria leggero per Windows.", L"Contratto di licenza", L"Esamina la licenza prima di installare MemLess.", L"Opzioni di installazione", L"Scegli la cartella e le funzioni da installare.", L"Controlla aggiornamenti automaticamente",
        L"Aggiornamento MemLess", L"È disponibile una nuova versione (%s) su GitHub!\n\nAprire la pagina di download?", L"Liberati %s (%lu%% -> %lu%%)", L"Pulizia memoria completata.", L"Ripristinare tutte le impostazioni?", L"%d min.",
        L"Controlla aggiornamenti", L"Stai usando la versione più recente.", L"Impossibile verificare gli aggiornamenti.", L"Questa procedura installerà MemLess v1.0.0.\r\n\r\nScegli la lingua e la cartella di destinazione, poi clicca Installa.", L"Installazione completata", L"MemLess è stato installato sul computer.",
        L"Grazie per aver scaricato e installato MemLess!\r\n\r\nMemLess è pronto per mantenere la memoria veloce e pulita.", L"Apri MemLess", L"Avvia automaticamente all'avvio", L"Fine", L"Installazione di MemLess", L"Attendere mentre MemLess viene installato.",
        L"Arresto delle istanze MemLess attive...", L"Estrazione dei file del programma...", L"Configurazione impostazioni...", L"Completamento installazione...", L"Disinstalla MemLess", L"Disinstallare MemLess dal computer?",
        L"MemLess è stato disinstallato.", L"Tema:", L"Chiaro", L"Scuro"
    },
    /* 14: Japanese */
    {
        L"操作(&A)", L"モニター(&M)", L"設定(&S)", L"ヘルプ(&H)", L"メモリ解放(&L)", L"終了(&X)",
        L"MemLess について(&A)", L"メモリ解放", L"\x25BE メモリ詳細", L"\x25B8 メモリ詳細", L"メモリ領域", L"使用中",
        L"空き", L"使用率", L"物理 RAM", L"ページファイル", L"コミットチャージ", L"システムキャッシュ",
        L"カーネルページ", L"非ページカーネル", L"MemLess を開く(&O)", L"解放対象", L"しきい値で解放", L"定期解放",
        L"設定(&S)...", L"無効", L"クリーニング", L"自動解放", L"全般", L"トレイ",
        L"情報", L"リセット", L"戻る", L"解放領域", L"除外プロセス", L"自動解放",
        L"使用率 (%) 以上で解放", L"間隔 (分) ごとに解放", L"全画面時は一時停止", L"ホットキー", L"解放:", L"全般",
        L"Windows 起動時に実行", L"管理者として実行 (UACスキップ)", L"最小化して起動", L"解放前に確認", L"常に手前に表示", L"トレイ通知",
        L"言語:", L"アイコン && 色", L"スタイル:", L"塗りつぶし", L"透過テキスト", L"フォント:",
        L"通常色:", L"警告 (%):", L"危険 (%):", L"マウス操作", L"左クリック:", L"中クリック:",
        L"例: obs64.exe; game.exe", L"表示 / 非表示", L"メモリ解放", L"何もしない", L"設定 && 情報", L"* 管理者権限が必要です。\n\n必要時に UAC で自動昇格します。",
        L"MemLess.ini を開く", L"MemLess について", L"MemLess v1.0.0\nメモリ消費を抑え、パフォーマンスを向上\n\nWindows 7 SP1 - Windows 11 対応の軽量 Win32 ツール", L"メモリ領域が選択されていません。", L"選択したメモリ領域を今すぐ解放しますか？", L"次へ >",
        L"インストール", L"キャンセル", L"ライセンス条項に同意する", L"インストール先:", L"参照...", L"インストールオプション:",
        L"デスクトップにショートカットを作成", L"スタートメニューに登録", L"完了後に MemLess を起動", L"必要容量:\r\n~262 KB", L"MemLess のインストールが完了しました！", L"MemLess セットアップへようこそ",
        L"軽量な Windows メモリ最適化・監視ツール。", L"ライセンス契約", L"インストール前にライセンス条項をご確認ください。", L"インストールオプション", L"インストール先とオプションを選択してください。", L"更新を自動的に確認する",
        L"MemLess アップデート", L"新しいバージョン (%s) が GitHub にあります！\n\nダウンロードページを開きますか？", L"%s を解放 (%lu%% -> %lu%%)", L"メモリ解放が完了しました。", L"すべての設定をリセットしますか？", L"%d 分",
        L"更新を確認", L"最新バージョンを使用しています。", L"更新の確認に失敗しました。", L"このウィザードは MemLess v1.0.0 をインストールします。\r\n\r\n言語とインストール先を選択して「インストール」をクリックしてください。", L"インストール完了", L"MemLess のインストールが完了しました。",
        L"MemLess をダウンロードしていただきありがとうございます！\r\n\r\nWindows のメモリを快適に保つ準備が整いました。", L"MemLess を開く", L"起動時に自動で開始する", L"完了", L"MemLess をインストール中", L"MemLess のインストールが完了するまでお待ちください。",
        L"実行中の MemLess を終了しています...", L"プログラムファイルを展開しています...", L"設定とアンインストーラーを登録中...", L"インストールを完了しています...", L"MemLess のアンインストール", L"MemLess をコンピューターからアンインストールしますか？",
        L"MemLess をアンインストールしました。", L"テーマ:", L"ライト", L"ダーク"
    },
    /* 15: Kazakh */
    {
        L"&Әрекет", L"&Монитор", L"&Баптаулар", L"&Анықтама", L"&Жадты босату", L"&Шығу",
        L"&MemLess туралы", L"Жадты босату", L"\x25BE Жад мәліметтері", L"\x25B8 Жад мәліметтері", L"Жад аймағы", L"Қолданылған",
        L"Бос", L"Жүктеме", L"Физикалық RAM", L"Беттеу файлы", L"Бөлінген жад", L"Жүйелік кэш",
        L"Беттелген ядро", L"Беттелмейтін ядро", L"&MemLess ашу", L"Тазалау аймақтары", L"Шектен асқанда", L"Әр уақытта",
        L"&Баптаулар...", L"Өшірулі", L"Тазалау", L"Авто-тазалау", L"Жалпы", L"Трей",
        L"Туралы", L"Қалпына келтіру", L"Артқа", L"Аймақтар", L"Процестерді қоспау", L"Авто-тазалау",
        L"Шектен асса (%)", L"Әр (мин) тазалау", L"Толық экранда кідірту", L"Пернелер", L"Тазалау:", L"Жалпы",
        L"Windows-пен бірге іске қосу", L"Әкімші ретінде іске қосу", L"Кішірейтіп бастау", L"Тазалау алдында растау", L"Әрқашан үстінде", L"Трей хабарламалары",
        L"Тіл:", L"Белгіше және түстер", L"Белгіше стилі:", L"Толық қорап", L"Мөлдір мәтін", L"Қаріп:",
        L"Қалыпты түс:", L"Ескерту (%):", L"Сыни (%):", L"Тышқан батырмалары", L"Сол жақ:", L"Ортаңғы:",
        L"Мысалы: obs64.exe; game.exe", L"Ашу / Жасыру", L"Жадты босату", L"Ештеңе", L"Баптау және ақпарат", L"* Әкімші құқықтары қажет.\n\nҚажет кезде UAC сұрайды.",
        L"MemLess.ini ашу", L"MemLess туралы", L"MemLess v1.0.0\nАз жад, жоғары өнімділік\n\nWindows 7 SP1 - Windows 11 үшін жеңіл Win32 құралы", L"Жад аймақтары таңдалмаған.", L"Таңдалған аймақтарды қазір тазалау керек пе?", L"Келесі >",
        L"Орнату", L"Болдырмау", L"Лицензия шарттарын қабылдаймын", L"Орнату қалтасы:", L"Шолу...", L"Орнату опциялары:",
        L"Жұмыс үстелінде жарлық жасау", L"Бастау мәзірінде жарлық жасау", L"Орнатудан кейін MemLess іске қосу", L"Қажетті орын:\r\n~262 KB", L"MemLess сәтті орнатылды!", L"MemLess орнатушысына қош келдіңіз",
        L"Windows жадын оңтайландыру және бақылау құралы.", L"Лицензиялық келісім", L"Орнату алдында лицензия шарттарын оқыңыз.", L"Орнату опциялары", L"Орнату қалтасын және параметрлерді таңдаңыз.", L"Жаңартуларды автоматты түрде тексеру",
        L"MemLess жаңартуы", L"GitHub-та жаңа нұсқа (%s) қолжетімді!\n\nЖүктеу бетін ашу керек пе?", L"%s босатылды (%lu%% -> %lu%%)", L"Жадты тазалау аяқталды.", L"Барлық баптауларды қалпына келтіру?", L"%d мин.",
        L"Жаңартуды тексеру", L"Сізде соңғы нұсқа орнатылған.", L"Жаңартуды тексеру сәтсіз.", L"Бұл шебер MemLess v1.0.0 бағдарламасын орнатады.\r\n\r\nТілді және қалтаны таңдап, Орнату түймесін басыңыз.", L"Орнату аяқталды", L"MemLess компьютеріңізге орнатылды.",
        L"MemLess бағдарламасын жүктеп, орнатқаныңыз үшін рахмет!\r\n\r\nБағдарлама жадты таза ұстауға дайын.", L"MemLess ашу", L"Жүйе қосылғанда автоматты іске қосу", L"Дайын", L"MemLess орнатылуда", L"MemLess орнатылғанша күте тұрыңыз.",
        L"Іске қосылған MemLess процестерін тоқтату...", L"Бағдарлама файлдарын шығару...", L"Баптауларды конфигурациялау...", L"Орнатуды аяқтау...", L"MemLess жою", L"MemLess бағдарламасын компьютерден жою керек пе?",
        L"MemLess жойылды.", L"Тақырып:", L"Ашық", L"Қараңғы"
    },
    /* 16: Korean */
    {
        L"작업(&A)", L"모니터(&M)", L"설정(&S)", L"도움말(&H)", L"메모리 정리(&L)", L"종료(&X)",
        L"MemLess 정보(&A)", L"메모리 정리", L"\x25BE 메모리 세부 정보", L"\x25B8 메모리 세부 정보", L"메모리 영역", L"사용됨",
        L"여유", L"부하", L"물리적 RAM", L"페이지 파일", L"커밋된 메모리", L"시스템 캐시",
        L"커널 페이징", L"커널 비페이징", L"MemLess 열기(&O)", L"정리 영역", L"초과 시 정리", L"주기적 정리",
        L"설정(&S)...", L"사용 안 함", L"정리", L"자동 정리", L"일반", L"트레이",
        L"정보", L"초기화", L"뒤로", L"영역", L"프로세스 제외", L"자동 정리",
        L"이상일 때 정리 (%)", L"매 (분)마다 정리", L"전체 화면 시 일시 중지", L"단축키", L"정리:", L"일반",
        L"Windows 시작 시 실행", L"관리자 권한 실행 (UAC 건너뛰기)", L"최소화하여 시작", L"정리 전 확인", L"항상 위에 표시", L"트레이 알림",
        L"언어:", L"아이콘 && 색상", L"아이콘 스타일:", L"채워진 상자", L"투명 텍스트", L"글꼴:",
        L"일반 색상:", L"경고 (%):", L"위험 (%):", L"마우스 클릭", L"왼쪽 클릭:", L"가운데 클릭:",
        L"예: obs64.exe; game.exe", L"열기 / 숨기기", L"메모리 정리", L"없음", L"설정 && 정보", L"* 관리자 권한이 필요합니다.\n\n필요 시 UAC로 자동 상승됩니다.",
        L"MemLess.ini 열기", L"MemLess 정보", L"MemLess v1.0.0\n더 적은 메모리, 더 높은 성능\n\nWindows 7 SP1 - Windows 11용 경량 Win32 유틸리티", L"선택된 메모리 영역이 없습니다.", L"선택한 메모리 영역을 지금 정리할까요?", L"다음 >",
        L"설치", L"취소", L"라이선스 계약 조건에 동의합니다", L"설치 폴더:", L"찾아보기...", L"설치 옵션 선택:",
        L"바탕 화면 바로 가기 만들기", L"시작 메뉴 바로 가기 만들기", L"설치 후 MemLess 실행", L"필요 공간:\r\n~262 KB", L"MemLess가 성공적으로 설치되었습니다!", L"MemLess 설치 마법사",
        L"가벼운 Windows 메모리 최적화 및 모니터.", L"라이선스 계약", L"설치하기 전에 라이선스 약관을 검토하세요.", L"설치 옵션", L"설치할 폴더와 옵션을 선택하세요.", L"자동으로 업데이트 확인",
        L"MemLess 업데이트", L"GitHub에 새 버전(%s)이 있습니다!\n\n다운로드 페이지를 여시겠습니까?", L"%s 확보됨 (%lu%% -> %lu%%)", L"메모리 정리가 완료되었습니다.", L"모든 설정을 초기화하시겠습니까?", L"%d분",
        L"업데이트 확인", L"최신 버전을 사용 중입니다.", L"업데이트를 확인할 수 없습니다.", L"이 마법사는 MemLess v1.0.0을 설치합니다.\r\n\r\n언어와 설치 폴더를 선택한 후 설치를 클릭하세요.", L"설치 완료", L"MemLess가 컴퓨터에 설치되었습니다.",
        L"MemLess를 다운로드하고 설치해 주셔서 감사합니다!\r\n\r\nWindows 메모리를 빠르고 깔끔하게 유지할 준비가 되었습니다.", L"MemLess 열기", L"부팅 후 자동 시작", L"마침", L"MemLess 설치 중", L"MemLess가 설치되는 동안 잠시 기다려 주세요.",
        L"실행 중인 MemLess 프로세스 종료 중...", L"프로그램 파일 압축 해제 중...", L"설정 및 제거 프로그램 구성 중...", L"설치 마무리 중...", L"MemLess 제거", L"컴퓨터에서 MemLess를 제거하시겠습니까?",
        L"MemLess가 제거되었습니다.", L"테마:", L"라이트", L"다크"
    },
    /* 17: Persian */
    {
        L"&عملیات", L"&پایش", L"&تنظیمات", L"&راهنما", L"&آزادسازی حافظه", L"&خروج",
        L"&درباره MemLess", L"آزادسازی حافظه", L"\x25BE جزئیات حافظه", L"\x25B8 جزئیات حافظه", L"بخش حافظه", L"مصرف‌شده",
        L"آزاد", L"بار", L"حافظه فیزیکی", L"فایل صفحه‌بندی", L"حافظه تعهدشده", L"کش سیستم",
        L"هسته صفحه‌بندی", L"هسته غیرصفحه‌ای", L"&باز کردن MemLess", L"مناطق پاکسازی", L"پاکسازی بالای", L"پاکسازی هر",
        L"&تنظیمات...", L"غیرفعال", L"پاکسازی", L"خودکار", L"عمومی", L"سینی سیستم",
        L"درباره", L"بازنشانی", L"بازگشت", L"بخش‌ها", L"استثنای پردازش‌ها", L"پاکسازی خودکار",
        L"پاکسازی بالای (%)", L"پاکسازی هر (دقیقه)", L"توقف در تمام‌صفحه", L"کلید میانبر", L"پاکسازی:", L"عمومی",
        L"شروع با ویندوز", L"اجرا به عنوان مدیر", L"شروع به صورت کوچک", L"تایید قبل از پاکسازی", L"همیشه در بالا", L"اعلان‌های سینی",
        L"زبان:", L"آیکون و رنگ‌ها", L"سبک آیکون:", L"کادر توپر", L"متن شفاف", L"فونت متن:",
        L"رنگ عادی:", L"هشدار (%):", L"بحرانی (%):", L"کلیک‌های ماوس", L"کلیک چپ:", L"کلیک وسط:",
        L"مثال: obs64.exe; game.exe", L"باز / پنهان", L"آزادسازی حافظه", L"هیچ‌کدام", L"تنظیمات و اطلاعات", L"* نیاز به دسترسی مدیر دارد.\n\nدر صورت نیاز با UAC اجرا می‌شود.",
        L"باز کردن MemLess.ini", L"درباره MemLess", L"MemLess v1.0.0\nمصرف حافظه کمتر، کارایی بیشتر\n\nابزار سبک پایش و پاکسازی حافظه برای ویندوز ۷ تا ۱۱", L"هیچ بخش حافظه‌ای انتخاب نشده است.", L"بخش‌های انتخاب‌شده اکنون پاکسازی شوند؟", L"بعدی >",
        L"نصب", L"لغو", L"شرایط توافق‌نامه مجوز را می‌پذیرم", L"پوشه مقصد:", L"مرور...", L"گزینه‌های نصب را انتخاب کنید:",
        L"ایجاد میانبر دسکتاپ", L"ایجاد میانبر منوی استارت", L"اجرای MemLess پس از نصب", L"فضای مورد نیاز:\r\n~262 KB", L"MemLess با موفقیت نصب شد!", L"به نصب MemLess خوش آمدید",
        L"بهینه‌ساز و پایشگر سبک حافظه ویندوز.", L"توافق‌نامه مجوز", L"پیش از نصب، شرایط مجوز را مطالعه کنید.", L"گزینه‌های نصب", L"پوشه و امکانات مورد نظر را انتخاب کنید.", L"بررسی خودکار به‌روزرسانی‌ها",
        L"به‌روزرسانی MemLess", L"نسخه جدید (%s) در GitHub موجود است!\n\nصفحه دانلود باز شود؟", L"%s آزاد شد (%lu%% -> %lu%%)", L"پاکسازی حافظه انجام شد.", L"بازنشانی تمام تنظیمات؟", L"%d دقیقه",
        L"بررسی به‌روزرسانی", L"شما از آخرین نسخه استفاده می‌کنید.", L"بررسی به‌روزرسانی ناموفق بود.", L"این راهنما MemLess v1.0.0 را نصب می‌کند.\r\n\r\nزبان و پوشه مقصد را انتخاب کرده و نصب را بزنید.", L"نصب کامل شد", L"MemLess روی رایانه شما نصب شد.",
        L"از دانلود و نصب MemLess سپاسگزاریم!\r\n\r\nبرنامه آماده بهینه‌سازی حافظه ویندوز شماست.", L"باز کردن MemLess", L"اجرای خودکار پس از بالا آمدن سیستم", L"پایان", L"در حال نصب MemLess", L"لطفاً تا پایان نصب MemLess صبر کنید.",
        L"متوقف کردن پردازش‌های فعال MemLess...", L"استخراج فایل‌های برنامه...", L"پیکربندی تنظیمات و حذف‌کننده...", L"پایان نصب...", L"حذف MemLess", L"آیا MemLess از رایانه شما حذف شود؟",
        L"MemLess حذف شد.", L"پوسته:", L"روشن", L"تیره"
    },
    /* 18: Polish */
    {
        L"&Akcja", L"&Monitor", L"&Ustawienia", L"&Pomoc", L"&Zwolnij RAM", L"&Zakończ",
        L"&O MemLess", L"Zwolnij RAM", L"\x25BE Szczegóły pamięci", L"\x25B8 Szczegóły pamięci", L"Obszar pamięci", L"Użyte",
        L"Wolne", L"Obciążenie", L"Fizyczna RAM", L"Plik stronicowania", L"Zadeklarowana", L"Pamięć podr. syst.",
        L"Jądro stronicowane", L"Jądro niestronic.", L"&Otwórz MemLess", L"Obszary czyszczenia", L"Czyść powyżej", L"Czyść co",
        L"&Ustawienia...", L"Wyłączone", L"Czyszczenie", L"Automatyczne", L"Ogólne", L"Zasobnik",
        L"O programie", L"Resetuj", L"Wstecz", L"Obszary", L"Wyklucz procesy", L"Auto-czyszczenie",
        L"Czyść powyżej (%)", L"Czyść co (min)", L"Wstrzymaj na pełnym ekranie", L"Skrót", L"Czyść:", L"Ogólne",
        L"Uruchamiaj z Windows", L"Uruchom jako Admin", L"Uruchom zminimalizowany", L"Potwierdź przed czyszczeniem", L"Zawsze na wierzchu", L"Powiadomienia",
        L"Język:", L"Ikona && Kolory", L"Styl ikony:", L"Pełne tło", L"Przezroczysty tekst", L"Czcionka:",
        L"Zwykły kolor:", L"Ostrzeżenie (%):", L"Krytyczne (%):", L"Kliknięcia myszy", L"Lewy przycisk:", L"Środkowy przycisk:",
        L"Przykład: obs64.exe; game.exe", L"Otwórz / Ukryj", L"Zwolnij RAM", L"Nic", L"Konfig && Info", L"* Wymaga uprawnień administratora.\n\nAutomatyczne UAC w razie potrzeby.",
        L"Otwórz MemLess.ini", L"O MemLess", L"MemLess v1.0.0\nMniej pamięci, więcej wydajności\n\nLekkie narzędzie Win32 dla Windows 7 SP1 - Windows 11", L"Nie wybrano żadnych obszarów pamięci.", L"Wyczyścić wybrane obszary teraz?", L"Dalej >",
        L"Instaluj", L"Anuluj", L"Akceptuję warunki umowy licencyjnej", L"Folder docelowy:", L"Przeglądaj...", L"Wybierz opcje instalacji:",
        L"Utwórz skrót na Pulpicie", L"Utwórz skrót w menu Start", L"Uruchom MemLess po instalacji", L"Wymagane miejsce:\r\n~262 KB", L"MemLess został pomyślnie zainstalowany!", L"Witamy w instalatorze MemLess",
        L"Lekki optymalizator i monitor pamięci dla Windows.", L"Umowa licencyjna", L"Przeczytaj warunki licencji przed instalacją.", L"Opcje instalacji", L"Wybierz folder docelowy oraz składniki.", L"Automatycznie sprawdzaj aktualizacje",
        L"Aktualizacja MemLess", L"Nowa wersja (%s) jest dostępna na GitHubie!\n\nOtworzyć stronę pobierania?", L"Zwolniono %s (%lu%% -> %lu%%)", L"Czyszczenie pamięci zakończone.", L"Przywrócić ustawienia domyślne?", L"%d min.",
        L"Sprawdź aktualizacje", L"Używasz najnowszej wersji.", L"Nie można sprawdzić aktualizacji.", L"Kreator zainstaluje MemLess v1.0.0.\r\n\r\nWybierz język oraz folder docelowy i kliknij Instaluj.", L"Instalacja zakończona", L"MemLess został zainstalowany.",
        L"Dziękujemy za pobranie i zainstalowanie MemLess!\r\n\r\nProgram jest gotowy do utrzymywania czystej pamięci.", L"Otwórz MemLess", L"Uruchamiaj automatycznie po starcie", L"Zakończ", L"Instalowanie MemLess", L"Proszę czekać, trwa instalacja MemLess.",
        L"Zatrzymywanie działających procesów...", L"Wypakowywanie plików programu...", L"Konfigurowanie ustawień...", L"Kończenie instalacji...", L"Odinstaluj MemLess", L"Odinstalować MemLess z komputera?",
        L"MemLess został odinstalowany.", L"Motyw:", L"Jasny", L"Ciemny"
    },
    /* 19: Portuguese (Brazil) */
    {
        L"&Ação", L"&Monitor", L"&Configurações", L"&Ajuda", L"&Liberar RAM", L"&Sair",
        L"&Sobre o MemLess", L"Liberar RAM", L"\x25BE Detalhes da memória", L"\x25B8 Detalhes da memória", L"Área de memória", L"Usada",
        L"Livre", L"Uso", L"RAM física", L"Arquivo de paginação", L"Memória confirmada", L"Cache do sistema",
        L"Kernel paginado", L"Kernel não paginado", L"&Abrir MemLess", L"Áreas de limpeza", L"Limpar acima de", L"Limpar a cada",
        L"&Configurações...", L"Desativado", L"Limpeza", L"Automático", L"Geral", L"Bandeja",
        L"Sobre", L"Redefinir", L"Voltar", L"Regiões", L"Excluir processos", L"Limpeza automática",
        L"Limpar acima (%)", L"Limpar a cada (min)", L"Pausar em tela cheia", L"Atalho", L"Limpar:", L"Geral",
        L"Iniciar com o Windows", L"Executar como Admin", L"Iniciar minimizado", L"Confirmar antes de limpar", L"Sempre no topo", L"Notificações na bandeja",
        L"Idioma:", L"Ícone && Cores", L"Estilo do ícone:", L"Caixa sólida", L"Texto transparente", L"Fonte:",
        L"Cor normal:", L"Aviso (%):", L"Crítico (%):", L"Cliques do mouse", L"Clique esquerdo:", L"Clique do meio:",
        L"Exemplo: obs64.exe; game.exe", L"Abrir / Ocultar", L"Liberar RAM", L"Nada", L"Config && Info", L"* Requer privilégios de Administrador.\n\nEleva via UAC automaticamente.",
        L"Abrir MemLess.ini", L"Sobre o MemLess", L"MemLess v1.0.0\nMenos memória, mais desempenho\n\nUtilitário Win32 leve para Windows 7 SP1 - Windows 11", L"Nenhuma região de memória selecionada.", L"Limpar as regiões selecionadas agora?", L"Avançar >",
        L"Instalar", L"Cancelar", L"Eu aceito os termos do Contrato de Licença", L"Pasta de destino:", L"Procurar...", L"Opções de instalação:",
        L"Criar atalho na Área de Trabalho", L"Criar atalho no Menu Iniciar", L"Iniciar MemLess após instalar", L"Espaço necessário:\r\n~262 KB", L"MemLess instalado com sucesso!", L"Bem-vindo ao MemLess Setup",
        L"Otimizador e monitor de memória leve para Windows.", L"Contrato de Licença", L"Revise os termos da licença antes de instalar.", L"Opções de Instalação", L"Escolha a pasta e os recursos desejados.", L"Verificar atualizações automaticamente",
        L"Atualização do MemLess", L"Uma nova versão (%s) está disponível no GitHub!\n\nAbrir a página de download?", L"%s liberados (%lu%% -> %lu%%)", L"Limpeza de memória concluída.", L"Redefinir todas as configurações?", L"%d min.",
        L"Verificar atualizações", L"Você já está na versão mais recente.", L"Não foi possível verificar atualizações.", L"Este assistente instalará o MemLess v1.0.0.\r\n\r\nEscolha o idioma e a pasta de destino e clique em Instalar.", L"Instalação Concluída", L"O MemLess foi instalado no seu computador.",
        L"Obrigado por baixar e instalar o MemLess!\r\n\r\nO MemLess está pronto para manter sua memória rápida e limpa.", L"Abrir MemLess", L"Iniciar automaticamente após ligar", L"Concluir", L"Instalando o MemLess", L"Aguarde enquanto o MemLess é instalado.",
        L"Encerrando instâncias em execução...", L"Extraindo arquivos do programa...", L"Configurando opções e desinstalador...", L"Finalizando instalação...", L"Desinstalar o MemLess", L"Desinstalar o MemLess do seu computador?",
        L"O MemLess foi desinstalado.", L"Tema:", L"Claro", L"Escuro"
    },
    /* 20: Portuguese */
    {
        L"&Ação", L"&Monitor", L"&Definições", L"&Ajuda", L"&Libertar RAM", L"&Sair",
        L"&Acerca do MemLess", L"Libertar RAM", L"\x25BE Detalhes da memória", L"\x25B8 Detalhes da memória", L"Área de memória", L"Usada",
        L"Livre", L"Carga", L"RAM física", L"Ficheiro de paginação", L"Memória atribuída", L"Cache do sistema",
        L"Kernel paginado", L"Kernel não paginado", L"&Abrir MemLess", L"Áreas a limpar", L"Limpar acima de", L"Limpar a cada",
        L"&Definições...", L"Desativado", L"Limpeza", L"Automático", L"Geral", L"Área notif.",
        L"Acerca", L"Repor", L"Voltar", L"Regiões", L"Excluir processos", L"Limpeza automática",
        L"Limpar acima (%)", L"Limpar a cada (min)", L"Pausa em ecrã inteiro", L"Atalho", L"Limpar:", L"Geral",
        L"Iniciar com o Windows", L"Executar como Admin", L"Iniciar minimizado", L"Confirmar antes de limpar", L"Sempre visível", L"Notificações",
        L"Idioma:", L"Ícone && Cores", L"Estilo do ícone:", L"Caixa sólida", L"Texto transparente", L"Tipo de letra:",
        L"Cor normal:", L"Aviso (%):", L"Crítico (%):", L"Cliques do rato", L"Clique esquerdo:", L"Clique central:",
        L"Exemplo: obs64.exe; game.exe", L"Abrir / Ocultar", L"Libertar RAM", L"Nada", L"Config && Info", L"* Requer privilégios de Administrador.\n\nEleva via UAC quando necessário.",
        L"Abrir MemLess.ini", L"Acerca do MemLess", L"MemLess v1.0.0\nMenos memória, mais desempenho\n\nUtilitário Win32 leve para Windows 7 SP1 - Windows 11", L"Nenhuma região de memória selecionada.", L"Limpar as regiões selecionadas agora?", L"Seguinte >",
        L"Instalar", L"Cancelar", L"Aceito os termos do Contrato de Licença", L"Pasta de destino:", L"Procurar...", L"Opções de instalação:",
        L"Criar atalho no Ambiente de Trabalho", L"Criar atalho no Menu Iniciar", L"Iniciar MemLess após instalar", L"Espaço necessário:\r\n~262 KB", L"MemLess instalado com sucesso!", L"Bem-vindo ao MemLess Setup",
        L"Otimizador e monitor de memória leve para Windows.", L"Contrato de Licença", L"Reveja os termos da licença antes de instalar.", L"Opções de Instalação", L"Escolha a pasta e as opções pretendidas.", L"Procurar atualizações automaticamente",
        L"Atualização do MemLess", L"Está disponível uma nova versão (%s) no GitHub!\n\nAbrir a página de transferência?", L"%s libertados (%lu%% -> %lu%%)", L"Limpeza de memória concluída.", L"Repor todas as definições?", L"%d min.",
        L"Procurar atualizações", L"Já tem a versão mais recente.", L"Não foi possível procurar atualizações.", L"Este assistente irá instalar o MemLess v1.0.0.\r\n\r\nEscolha o idioma e a pasta e clique em Instalar.", L"Instalação Concluída", L"O MemLess foi instalado no seu computador.",
        L"Obrigado por transferir e instalar o MemLess!\r\n\r\nO MemLess está pronto para manter a memória rápida e limpa.", L"Abrir MemLess", L"Iniciar automaticamente após o arranque", L"Concluir", L"A instalar o MemLess", L"Aguarde enquanto o MemLess é instalado.",
        L"A terminar instâncias em execução...", L"A extrair ficheiros do programa...", L"A configurar definições...", L"A concluir instalação...", L"Desinstalar o MemLess", L"Desinstalar o MemLess do seu computador?",
        L"O MemLess foi desinstalado.", L"Tema:", L"Claro", L"Escuro"
    },
    /* 21: Romanian */
    {
        L"&Acțiune", L"&Monitor", L"&Setări", L"&Ajutor", L"&Eliberează RAM", L"&Ieșire",
        L"&Despre MemLess", L"Eliberează RAM", L"\x25BE Detalii memorie", L"\x25B8 Detalii memorie", L"Zonă memorie", L"Utilizat",
        L"Liber", L"Încărcare", L"RAM fizic", L"Fișier paginare", L"Memorie alocată", L"Cache sistem",
        L"Kernel paginat", L"Kernel nepaginat", L"&Deschide MemLess", L"Zone de curățat", L"Curăță peste", L"Curăță la fiecare",
        L"&Setări...", L"Dezactivat", L"Curățare", L"Automat", L"General", L"Bară sistem",
        L"Despre", L"Resetare", L"Înapoi", L"Regiuni", L"Exclude procese", L"Curățare automată",
        L"Curăță peste (%)", L"La fiecare (min)", L"Pauză pe ecran complet", L"Scurtătură", L"Curăță:", L"General",
        L"Pornește cu Windows", L"Rulează ca Admin", L"Pornește minimizat", L"Confirmă înainte", L"Mereu deasupra", L"Notificări",
        L"Limbă:", L"Pictogramă && Culori", L"Stil pictogramă:", L"Casetă plină", L"Text transparent", L"Font text:",
        L"Culoare normală:", L"Avertizare (%):", L"Critic (%):", L"Clicuri mouse", L"Clic stânga:", L"Clic mijloc:",
        L"Exemplu: obs64.exe; game.exe", L"Deschide / Ascunde", L"Eliberează RAM", L"Nimic", L"Config && Info", L"* Necesită drepturi de administrator.\n\nSolicită UAC automat când e necesar.",
        L"Deschide MemLess.ini", L"Despre MemLess", L"MemLess v1.0.0\nMai puțină memorie, performanță mai bună\n\nUtilitar Win32 ușor pentru Windows 7 SP1 - Windows 11", L"Nicio regiune de memorie selectată.", L"Curățați regiunile selectate acum?", L"Înainte >",
        L"Instalare", L"Anulare", L"Accept termenii acordului de licență", L"Dosar destinație:", L"Răsfoire...", L"Opțiuni instalare:",
        L"Creează scurtătură pe Desktop", L"Creează scurtătură în Start Menu", L"Pornește MemLess după instalare", L"Spațiu necesar:\r\n~262 KB", L"MemLess a fost instalat cu succes!", L"Bun venit la MemLess Setup",
        L"Optimizator și monitor ușor de memorie pentru Windows.", L"Acord de licență", L"Consultați termenii licenței înainte de instalare.", L"Opțiuni de instalare", L"Alegeți folderul și opțiunile dorite.", L"Verifică automat actualizările",
        L"Actualizare MemLess", L"O nouă versiune (%s) este disponibilă pe GitHub!\n\nDeschideți pagina de descărcare?", L"Eliberat %s (%lu%% -> %lu%%)", L"Curățarea memoriei s-a încheiat.", L"Resetați toate setările?", L"%d min.",
        L"Caută actualizări", L"Folosiți cea mai recentă versiune.", L"Nu s-au putut verifica actualizările.", L"Acest expert va instala MemLess v1.0.0.\r\n\r\nAlegeți limba și dosarul destinație, apoi apăsați Instalare.", L"Instalare finalizată", L"MemLess a fost instalat pe computer.",
        L"Vă mulțumim că ați descărcat și instalat MemLess!\r\n\r\nMemLess este gata să mențină memoria rapidă și curată.", L"Deschide MemLess", L"Pornire automată după boot", L"Finalizare", L"Instalare MemLess", L"Vă rugăm așteptați instalarea MemLess.",
        L"Oprire instanțe MemLess active...", L"Extragere fișiere program...", L"Configurare setări și dezinstalare...", L"Finalizare instalare...", L"Dezinstalare MemLess", L"Dezinstalați MemLess de pe computer?",
        L"MemLess a fost dezinstalat.", L"Temă:", L"Luminos", L"Întunecat"
    },
    /* 22: Russian */
    {
        L"&Действие", L"&Монитор", L"&Настройки", L"&Справка", L"&Очистить память", L"&Выход",
        L"&О MemLess", L"Очистить память", L"\x25BE Подробности памяти", L"\x25B8 Подробности памяти", L"Область памяти", L"Занято",
        L"Свободно", L"Нагрузка", L"Физическая RAM", L"Файл подкачки", L"Выделенная память", L"Системный кэш",
        L"Страничное ядро", L"Нестраничное ядро", L"&Открыть MemLess", L"Области очистки", L"Очищать выше", L"Очищать каждые",
        L"&Настройки...", L"Отключено", L"Очистка", L"Автоочистка", L"Общие", L"Трей",
        L"О программе", L"Сброс", L"Назад", L"Области", L"Исключить процессы", L"Автоочистка",
        L"Очищать выше (%)", L"Очищать каждые (мин)", L"Пауза в полном экране", L"Горячая клавиша", L"Очистка:", L"Общие",
        L"Запускать с Windows", L"Запуск от Админа", L"Запускать свернутым", L"Подтверждать очистку", L"Поверх всех окон", L"Уведомления в трее",
        L"Язык:", L"Значок && Цвета", L"Стиль значка:", L"Сплошной фон", L"Прозрачный текст", L"Шрифт:",
        L"Обычный цвет:", L"Предупреждение (%):", L"Критично (%):", L"Клики мыши", L"Левый клик:", L"Средний клик:",
        L"Пример: obs64.exe; game.exe", L"Открыть / Скрыть", L"Очистить память", L"Ничего", L"Конфиг && Инфо", L"* Требуются права администратора.\n\nАвтоматический запрос UAC при необходимости.",
        L"Открыть MemLess.ini", L"О программе MemLess", L"MemLess v1.0.0\nМеньше памяти — выше производительность\n\nЛегкая Win32 утилита для Windows 7 SP1 - Windows 11", L"Не выбраны области памяти в настройках.", L"Очистить выбранные области памяти сейчас?", L"Далее >",
        L"Установить", L"Отмена", L"Я принимаю условия лицензионного соглашения", L"Папка установки:", L"Обзор...", L"Выберите параметры:",
        L"Ярлык на рабочем столе", L"Ярлык в меню Пуск", L"Запустить MemLess после установки", L"Требуется места:\r\n~262 KB", L"MemLess успешно установлен!", L"Добро пожаловать в MemLess",
        L"Легкий оптимизатор и монитор памяти для Windows.", L"Лицензионное соглашение", L"Пожалуйста, ознакомьтесь с лицензией перед установкой.", L"Параметры установки", L"Выберите папку и компоненты для установки.", L"Автоматически проверять обновления",
        L"Обновление MemLess", L"Доступна новая версия (%s) на GitHub!\n\nОткрыть страницу загрузки?", L"Освобождено %s (%lu%% -> %lu%%)", L"Очистка памяти завершена.", L"Сбросить все настройки?", L"%d мин.",
        L"Проверить обновления", L"У вас установлена последняя версия.", L"Не удалось проверить обновления.", L"Мастер установит MemLess v1.0.0 на ваш компьютер.\r\n\r\nВыберите язык и папку установки, затем нажмите Установить.", L"Установка завершена", L"MemLess успешно установлен.",
        L"Спасибо за скачивание и установку MemLess!\r\n\r\nПрограмма готова поддерживать вашу память быстрой и чистой.", L"Открыть MemLess", L"Автозапуск после загрузки Windows", L"Готово", L"Установка MemLess", L"Пожалуйста, подождите, идет установка MemLess.",
        L"Остановка запущенных процессов MemLess...", L"Распаковка файлов программы...", L"Настройка параметров и удаления...", L"Завершение установки...", L"Удаление MemLess", L"Удалить MemLess с вашего компьютера?",
        L"MemLess удалён.", L"Тема:", L"Светлая", L"Тёмная"
    },
    /* 23: Serbian (Cyrillic) */
    {
        L"&Акција", L"&Монитор", L"&Подешавања", L"&Помоћ", L"&Очисти RAM", L"&Излаз",
        L"&О програму", L"Очисти RAM", L"\x25BE Детаљи меморије", L"\x25B8 Детаљи меморије", L"Меморијски простор", L"Заузето",
        L"Слободно", L"Оптерећење", L"Физичка RAM", L"Пејџинг фајл", L"Обавезна меморија", L"Системски кеш",
        L"Странично језгро", L"Нестранично језгро", L"&Отвори MemLess", L"Области чишћења", L"Чисти изнад", L"Чисти сваких",
        L"&Подешавања...", L"Искључено", L"Чишћење", L"Аутоматски", L"Опште", L"Треј",
        L"О програму", L"Ресетуј", L"Назад", L"Области", L"Искључи процесе", L"Ауто-чишћење",
        L"Чисти изнад (%)", L"Чисти сваких (мин)", L"Пауза у пуном екрану", L"Пречица", L"Чисти:", L"Опште",
        L"Покрени са Windows-ом", L"Покрени као Админ", L"Покрени умањено", L"Потврди пре чишћења", L"Увек на врху", L"Обавештења у треју",
        L"Језик:", L"Икона и боје", L"Стил иконе:", L"Пун оквир", L"Провидан текст", L"Фонт:",
        L"Нормална боја:", L"Упозорење (%):", L"Критично (%):", L"Кликови миша", L"Леви клик:", L"Средњи клик:",
        L"Пример: obs64.exe; game.exe", L"Отвори / Сакриј", L"Очисти RAM", L"Ништа", L"Конфиг и инфо", L"* Потребна администраторска права.\n\nАутоматски тражи UAC по потреби.",
        L"Отвори MemLess.ini", L"О програму MemLess", L"MemLess v1.0.0\nМање меморије, веће перформансе\n\nЛагани Win32 алат за Windows 7 SP1 - Windows 11", L"Нису изабране области меморије.", L"Очистити изабране области сада?", L"Даље >",
        L"Инсталирај", L"Откажи", L"Прихватам услове лиценце", L"Одредишна фасцикла:", L"Претражи...", L"Изаберите опције:",
        L"Пречица на радној површини", L"Пречица у Старт менију", L"Покрени MemLess након инсталације", L"Потребан простор:\r\n~262 KB", L"MemLess је успешно инсталиран!", L"Добродошли у MemLess",
        L"Лагани оптимизатор и монитор меморије за Windows.", L"Уговор о лиценци", L"Прегледајте лиценцу пре инсталације.", L"Опције инсталације", L"Изаберите фасциклу и компоненте.", L"Аутоматски проверавај ажурирања",
        L"Ажурирање MemLess-а", L"Нова верзија (%s) је доступна на GitHub-у!\n\nОтворити страницу за преузимање?", L"Ослобођено %s (%lu%% -> %lu%%)", L"Чишћење меморије завршено.", L"Ресетовати сва подешавања?", L"%d мин.",
        L"Провери ажурирања", L"Користите најновију верзију.", L"Провера ажурирања није успела.", L"Овај чаробњак ће инсталирати MemLess v1.0.0.\r\n\r\nИзаберите језик и фасциклу, затим кликните Инсталирај.", L"Инсталација завршена", L"MemLess је успешно инсталиран.",
        L"Хвала што сте преузели и инсталирали MemLess!\r\n\r\nMemLess је спреман да одржава вашу меморију брзом.", L"Отвори MemLess", L"Аутоматско покретање по укључивању", L"Заврши", L"Инсталирање MemLess-а", L"Сачекајте док се MemLess инсталира.",
        L"Заустављање покренутих процеса...", L"Распакивање фајлова програма...", L"Подешавање и регистрација...", L"Завршавање инсталације...", L"Деинсталација MemLess-а", L"Уклонити MemLess са рачунара?",
        L"MemLess је уклоњен.", L"Тема:", L"Светла", L"Тамна"
    },
    /* 24: Serbian (Latin) */
    {
        L"&Akcija", L"&Monitor", L"&Podešavanja", L"&Pomoć", L"&Očisti RAM", L"&Izlaz",
        L"&O programu", L"Očisti RAM", L"\x25BE Detalji memorije", L"\x25B8 Detalji memorije", L"Memorijski prostor", L"Zauzeto",
        L"Slobodno", L"Opterećenje", L"Fizička RAM", L"Pejdžing fajl", L"Obavezna memorija", L"Sistemski keš",
        L"Stranično jezgro", L"Nestran. jezgro", L"&Otvori MemLess", L"Oblasti čišćenja", L"Čisti iznad", L"Čisti svakih",
        L"&Podešavanja...", L"Isključeno", L"Čišćenje", L"Automatski", L"Opšte", L"Trej",
        L"O programu", L"Resetuj", L"Nazad", L"Oblasti", L"Isključi procese", L"Auto-čišćenje",
        L"Čisti iznad (%)", L"Čisti svakih (min)", L"Pauza u punom ekranu", L"Prečica", L"Čisti:", L"Opšte",
        L"Pokreni sa Windows-om", L"Pokreni kao Admin", L"Pokreni umanjeno", L"Potvrdi pre čišćenja", L"Uvek na vrhu", L"Obaveštenja u treju",
        L"Jezik:", L"Ikona && Boje", L"Stil ikone:", L"Pun okvir", L"Providan tekst", L"Font:",
        L"Normalna boja:", L"Upozorenje (%):", L"Kritično (%):", L"Klikovi miša", L"Levi klik:", L"Srednji klik:",
        L"Primer: obs64.exe; game.exe", L"Otvori / Sakrij", L"Očisti RAM", L"Ništa", L"Konfig && Info", L"* Potrebna administratorska prava.\n\nAutomatski traži UAC po potrebi.",
        L"Otvori MemLess.ini", L"O programu MemLess", L"MemLess v1.0.0\nManje memorije, veće performanse\n\nLagani Win32 alat za Windows 7 SP1 - Windows 11", L"Nisu izabrane oblasti memorije.", L"Očistiti izabrane oblasti sada?", L"Dalje >",
        L"Instaliraj", L"Otkaži", L"Prihvatam uslove licence", L"Odredišna fascikla:", L"Pretraži...", L"Izaberite opcije:",
        L"Prečica na radnoj površini", L"Prečica u Start meniju", L"Pokreni MemLess nakon instalacije", L"Potreban prostor:\r\n~262 KB", L"MemLess je uspešno instaliran!", L"Dobrodošli u MemLess",
        L"Lagani optimizator i monitor memorije za Windows.", L"Ugovor o licenci", L"Pregledajte licencu pre instalacije.", L"Opcije instalacije", L"Izaberite fasciklu i komponente.", L"Automatski proveravaj ažuriranja",
        L"Ažuriranje MemLess-a", L"Nova verzija (%s) je dostupna na GitHub-u!\n\nOtvoriti stranicu za preuzimanje?", L"Oslobođeno %s (%lu%% -> %lu%%)", L"Čišćenje memorije završeno.", L"Resetovati sva podešavanja?", L"%d min.",
        L"Proveri ažuriranja", L"Koristite najnoviju verziju.", L"Provera ažuriranja nije uspela.", L"Ovaj čarobnjak će instalirati MemLess v1.0.0.\r\n\r\nIzaberite jezik i fasciklu, zatim kliknite Instaliraj.", L"Instalacija završena", L"MemLess je uspešno instaliran.",
        L"Hvala što ste preuzeli i instalirali MemLess!\r\n\r\nMemLess je spreman da održava vašu memoriju brzom.", L"Otvori MemLess", L"Automatsko pokretanje po uključivanju", L"Završi", L"Instaliranje MemLess-a", L"Sačekajte dok se MemLess instalira.",
        L"Zaustavljanje pokrenutih procesa...", L"Raspakivanje fajlova programa...", L"Podešavanje i registracija...", L"Završavanje instalacije...", L"Deinstalacija MemLess-a", L"Ukloniti MemLess sa računara?",
        L"MemLess je uklonjen.", L"Tema:", L"Svetla", L"Tamna"
    },
    /* 25: Slovak */
    {
        L"&Akcia", L"&Monitor", L"&Nastavenia", L"&Pomocník", L"&Uvoľniť RAM", L"&Ukončiť",
        L"&O aplikácii", L"Uvoľniť RAM", L"\x25BE Detaily pamäte", L"\x25B8 Detaily pamäte", L"Pamäťový fond", L"Využité",
        L"Voľné", L"Záťaž", L"Fyzická RAM", L"Stránkovací súbor", L"Pridelená pamäť", L"Systémová cache",
        L"Stránkované jadro", L"Nestránkované jadro", L"&Otvoriť MemLess", L"Oblasti čistenia", L"Čistiť nad", L"Čistiť každých",
        L"&Nastavenia...", L"Vypnuté", L"Čistenie", L"Automaticky", L"Všeobecné", L"Lišta",
        L"O aplikácii", L"Obnoviť", L"Späť", L"Oblasti", L"Vylúčiť procesy", L"Automatické čistenie",
        L"Čistiť nad (%)", L"Čistiť každých (min)", L"Pozastaviť na celej obrazovke", L"Klávesová skratka", L"Čistiť:", L"Všeobecné",
        L"Spustiť s Windows", L"Spustiť ako správca", L"Spustiť minimalizovane", L"Potvrdiť pred čistením", L"Vždy navrchu", L"Oznámenia v lište",
        L"Jazyk:", L"Ikona a farby", L"Štýl ikony:", L"Plný box", L"Priehľadný text", L"Písmo:",
        L"Normálna farba:", L"Varovanie (%):", L"Kritické (%):", L"Kliknutia myšou", L"Ľavé kliknutie:", L"Stredné kliknutie:",
        L"Príklad: obs64.exe; game.exe", L"Otvoriť / Skryť", L"Uvoľniť RAM", L"Nič", L"Konfig && Info", L"* Vyžaduje práva správcu.\n\nV prípade potreby zvýši práva cez UAC.",
        L"Otvoriť MemLess.ini", L"O aplikácii MemLess", L"MemLess v1.0.0\nMenej pamäte, vyšší výkon\n\nĽahký natívny Win32 nástroj pre Windows 7 SP1 - Windows 11", L"Nie sú vybraté žiadne oblasti pamäte.", L"Vyčistiť vybraté oblasti teraz?", L"Ďalej >",
        L"Inštalovať", L"Zrušiť", L"Prijímam podmienky licenčnej zmluvy", L"Cieľový priečinok:", L"Prehľadávať...", L"Možnosti inštalácie:",
        L"Vytvoriť zástupcu na ploche", L"Vytvoriť zástupcu v ponuke Štart", L"Spustiť MemLess po inštalácii", L"Potrebné miesto:\r\n~262 KB", L"MemLess bol úspešne nainštalovaný!", L"Vitajte v inštalácii MemLess",
        L"Ľahký optimalizátor a monitor pamäte pre Windows.", L"Licenčná zmluva", L"Pred inštaláciou si prečítajte licenčné podmienky.", L"Možnosti inštalácie", L"Vyberte priečinok a súčasti na inštaláciu.", L"Automaticky kontrolovať aktualizácie",
        L"Aktualizácia MemLess", L"Na GitHube je dostupná nová verzia (%s)!\n\nOtvoriť stránku na stiahnutie?", L"Uvoľnených %s (%lu%% -> %lu%%)", L"Čistenie pamäte dokončené.", L"Obnoviť všetky nastavenia?", L"%d min.",
        L"Skontrolovať aktualizácie", L"Používate najnovšiu verziu.", L"Nepodarilo sa skontrolovať aktualizácie.", L"Tento sprievodca nainštaluje MemLess v1.0.0.\r\n\r\nVyberte jazyk a priečinok a kliknite na Inštalovať.", L"Inštalácia dokončená", L"MemLess bol úspešne nainštalovaný.",
        L"Ďakujeme za stiahnutie a inštaláciu MemLess!\r\n\r\nMemLess je pripravený udržiavať vašu pamäť čistú.", L"Otvoriť MemLess", L"Automaticky spustiť po štarte", L"Dokončiť", L"Inštalácia MemLess", L"Počkajte prosím, MemLess sa inštaluje.",
        L"Ukončovanie bežiacich procesov MemLess...", L"Rozbaľovanie súborov programu...", L"Konfigurácia nastavení...", L"Dokončovanie inštalácie...", L"Odinštalovať MemLess", L"Odinštalovať MemLess z počítača?",
        L"MemLess bol odinštalovaný.", L"Motív:", L"Svetlý", L"Tmavý"
    },
    /* 26: Spanish */
    {
        L"&Acción", L"&Monitor", L"&Ajustes", L"&Ayuda", L"&Liberar RAM", L"&Salir",
        L"&Acerca de MemLess", L"Liberar RAM", L"\x25BE Detalles de memoria", L"\x25B8 Detalles de memoria", L"Área de memoria", L"Usada",
        L"Libre", L"Carga", L"RAM física", L"Archivo de paginación", L"Memoria confirmada", L"Caché del sistema",
        L"Kernel paginado", L"Kernel no paginado", L"&Abrir MemLess", L"Áreas a limpiar", L"Limpiar si supera", L"Limpiar cada",
        L"&Ajustes...", L"Desactivado", L"Limpieza", L"Automático", L"General", L"Bandeja",
        L"Acerca de", L"Restablecer", L"Atrás", L"Regiones", L"Excluir procesos", L"Limpieza automática",
        L"Limpiar sobre (%)", L"Limpiar cada (min)", L"Pausar en pantalla completa", L"Atajo", L"Limpiar:", L"General",
        L"Iniciar con Windows", L"Ejecutar como Admin", L"Iniciar minimizado", L"Confirmar antes", L"Siempre visible", L"Notificaciones",
        L"Idioma:", L"Icono && Colores", L"Estilo de icono:", L"Caja sólida", L"Texto transparente", L"Fuente:",
        L"Color normal:", L"Aviso (%):", L"Crítico (%):", L"Clics del ratón", L"Clic izquierdo:", L"Clic central:",
        L"Ejemplo: obs64.exe; game.exe", L"Abrir / Ocultar", L"Liberar RAM", L"Nada", L"Config && Info", L"* Requiere privilegios de administrador.\n\nSolicita UAC automáticamente si es necesario.",
        L"Abrir MemLess.ini", L"Acerca de MemLess", L"MemLess v1.0.0\nMenos memoria, más rendimiento\n\nUtilidad Win32 ligera para Windows 7 SP1 - Windows 11", L"No hay regiones seleccionadas.", L"¿Limpiar las regiones seleccionadas ahora?", L"Siguiente >",
        L"Instalar", L"Cancelar", L"Acepto los términos del Contrato de Licencia", L"Carpeta de destino:", L"Examinar...", L"Opciones de instalación:",
        L"Crear acceso directo en el Escritorio", L"Crear acceso directo en el Menú Inicio", L"Iniciar MemLess tras instalar", L"Espacio requerido:\r\n~262 KB", L"¡MemLess se ha instalado correctamente!", L"Bienvenido a MemLess Setup",
        L"Optimizador y monitor ligero de memoria para Windows.", L"Acuerdo de Licencia", L"Revise los términos de la licencia antes de instalar.", L"Opciones de Instalación", L"Elija la carpeta y funciones que desea instalar.", L"Buscar actualizaciones automáticamente",
        L"Actualización de MemLess", L"¡Hay una nueva versión (%s) disponible en GitHub!\n\n¿Abrir la página de descarga?", L"Liberados %s (%lu%% -> %lu%%)", L"Limpieza de memoria completada.", L"¿Restablecer todos los ajustes?", L"%d min.",
        L"Buscar actualizaciones", L"Ya tienes la última versión.", L"No se pudieron buscar actualizaciones.", L"Este asistente instalará MemLess v1.0.0.\r\n\r\nElige idioma y carpeta de destino y pulsa Instalar.", L"Instalación completada", L"MemLess se ha instalado en tu equipo.",
        L"¡Gracias por descargar e instalar MemLess!\r\n\r\nMemLess está listo para mantener tu memoria rápida y limpia.", L"Abrir MemLess", L"Iniciar automáticamente al arrancar", L"Finalizar", L"Instalando MemLess", L"Espere mientras se instala MemLess.",
        L"Deteniendo instancias en ejecución...", L"Extrayendo archivos del programa...", L"Configurando ajustes y desinstalador...", L"Finalizando instalación...", L"Desinstalar MemLess", L"¿Desinstalar MemLess de tu equipo?",
        L"MemLess se ha desinstalado.", L"Tema:", L"Claro", L"Oscuro"
    },
    /* 27: Swedish */
    {
        L"&Åtgärd", L"&Övervakare", L"&Inställningar", L"&Hjälp", L"&Rensa RAM", L"&Avsluta",
        L"&Om MemLess", L"Rensa RAM", L"\x25BE Minnesdetaljer", L"\x25B8 Minnesdetaljer", L"Minnespool", L"Använt",
        L"Ledigt", L"Last", L"Fysiskt RAM", L"Växlingsfil", L"Bekräftat minne", L"Systemcache",
        L"Växlad kernel", L"Ej växlad kernel", L"&Öppna MemLess", L"Rensa områden", L"Rensa över", L"Rensa varje",
        L"&Inställningar...", L"Inaktiverad", L"Rensning", L"Automatisk", L"Allmänt", L"Meddelandefält",
        L"Om", L"Återställ", L"Tillbaka", L"Områden", L"Uteslut processer", L"Auto-rensning",
        L"Rensa över (%)", L"Rensa varje (min)", L"Pausa i helskärm", L"Snabbkommando", L"Rensa:", L"Allmänt",
        L"Starta med Windows", L"Kör som Admin", L"Starta minimerad", L"Bekräfta före rensning", L"Alltid överst", L"Aviseringar",
        L"Språk:", L"Ikon && Färger", L"Ikonstil:", L"Solid ruta", L"Transparent text", L"Teckensnitt:",
        L"Normal färg:", L"Varning (%):", L"Kritisk (%):", L"Musklick", L"Vänsterklick:", L"Mittenklick:",
        L"Exempel: obs64.exe; game.exe", L"Öppna / Dölj", L"Rensa RAM", L"Gör inget", L"Konfig && Info", L"* Kräver administratörsrättigheter.\n\nBegär UAC automatiskt vid behov.",
        L"Öppna MemLess.ini", L"Om MemLess", L"MemLess v1.0.0\nMindre minne, bättre prestanda\n\nLätt Win32-verktyg för Windows 7 SP1 - Windows 11", L"Inga minnesområden valda.", L"Rensa valda minnesområden nu?", L"Nästa >",
        L"Installera", L"Avbryt", L"Jag godkänner licensvillkoren", L"Målmapp:", L"Bläddra...", L"Välj installationsalternativ:",
        L"Skapa skrivbordsgenväg", L"Skapa Startmeny-genväg", L"Starta MemLess efter installation", L"Utrymme krävs:\r\n~262 KB", L"MemLess har installerats!", L"Välkommen till MemLess",
        L"Lätt Windows-minnesoptimerare och övervakare.", L"Licensavtal", L"Granska licensvillkoren före installation.", L"Installationsalternativ", L"Välj mapp och komponenter att installera.", L"Sök efter uppdateringar automatiskt",
        L"MemLess-uppdatering", L"En ny version (%s) finns på GitHub!\n\nÖppna nedladdningssidan nu?", L"Frigjorde %s (%lu%% -> %lu%%)", L"Minnesrensning slutförd.", L"Återställ alla inställningar?", L"%d min.",
        L"Sök efter uppdateringar", L"Du använder den senaste versionen.", L"Kunde inte söka efter uppdateringar.", L"Guiden installerar MemLess v1.0.0.\r\n\r\nVälj språk och målmapp nedan och klicka på Installera.", L"Installationen slutförd", L"MemLess har installerats på din dator.",
        L"Tack för att du laddade ner och installerade MemLess!\r\n\r\nMemLess är redo att hålla ditt minne snabbt och rent.", L"Öppna MemLess", L"Starta automatiskt efter omstart", L"Slutför", L"Installerar MemLess", L"Vänta medan MemLess installeras.",
        L"Stoppar körande MemLess-processer...", L"Packar upp programfiler...", L"Konfigurerar inställningar...", L"Slutför installationen...", L"Avinstallera MemLess", L"Avinstallera MemLess från datorn?",
        L"MemLess har avinstallerats.", L"Tema:", L"Ljust", L"Mörkt"
    },
    /* 28: Turkish */
    {
        L"&Eylem", L"&İzleyici", L"&Ayarlar", L"&Yardım", L"&Belleği Temizle", L"&Çıkış",
        L"&MemLess Hakkında", L"Belleği Temizle", L"\x25BE Bellek Ayrıntıları", L"\x25B8 Bellek Ayrıntıları", L"Bellek Havuzu", L"Kullanılan",
        L"Boş", L"Yük", L"Fiziksel RAM", L"Disk Belleği", L"Onaylanan", L"Sistem Önbelleği",
        L"Sayfalı Çekirdek", L"Sayfasız Çekirdek", L"&MemLess'i Aç", L"Temizleme alanları", L"Üzerindeyse temizle", L"Her sürede temizle",
        L"&Ayarlar...", L"Devre dışı", L"Temizleme", L"Otomatik", L"Genel", L"Tepsi",
        L"Hakkında", L"Sıfırla", L"Geri", L"Alanlar", L"İşlemleri hariç tut", L"Oto-Temizleme",
        L"Şunun üzerinde (%)", L"Her (dk) temizle", L"Tam ekranda duraklat", L"Kısayol", L"Temizle:", L"Genel",
        L"Windows ile başlat", L"Yönetici olarak çalıştır", L"Simge durumunda başlat", L"Temizlemeden önce sor", L"Her zaman üstte", L"Tepsi bildirimleri",
        L"Dil:", L"Simge && Renkler", L"Simge stili:", L"Dolu kutu", L"Şeffaf metin", L"Yazı tipi:",
        L"Normal renk:", L"Uyarı (%):", L"Kritik (%):", L"Fare Tıklamaları", L"Sol tık:", L"Orta tık:",
        L"Örnek: obs64.exe; game.exe", L"Aç / Gizle", L"Belleği temizle", L"Hiçbir şey", L"Yapılandırma && Bilgi", L"* Yönetici hakları gerektirir.\n\nGerektiğinde UAC ile yükselir.",
        L"MemLess.ini Aç", L"MemLess Hakkında", L"MemLess v1.0.0\nDaha Az Bellek, Daha Fazla Performans\n\nWindows 7 SP1 - Windows 11 için hafif Win32 aracı", L"Seçili bellek alanı yok.", L"Seçili bellek alanları şimdi temizlensin mi?", L"İleri >",
        L"Kur", L"İptal", L"Lisans Sözleşmesi şartlarını kabul ediyorum", L"Hedef Klasör:", L"Gözat...", L"Kurulum seçeneklerini seçin:",
        L"Masaüstü kısayolu oluştur", L"Başlat Menüsü kısayolu oluştur", L"Kurulumdan sonra MemLess'i başlat", L"Gerekli alan:\r\n~262 KB", L"MemLess başarıyla kuruldu!", L"MemLess Kurulumuna Hoş Geldiniz",
        L"Hafif Windows bellek iyileştirici ve izleyici.", L"Lisans Sözleşmesi", L"Kurulumdan önce lisans şartlarını inceleyin.", L"Kurulum Seçenekleri", L"Kurulacak klasörü ve özellikleri seçin.", L"Güncellemeleri otomatik denetle",
        L"MemLess Güncellemesi", L"GitHub'da yeni bir sürüm (%s) mevcut!\n\nİndirme sayfası açılsın mı?", L"%s temizlendi (%lu%% -> %lu%%)", L"Bellek temizliği tamamlandı.", L"Tüm ayarlar sıfırlansın mı?", L"%d dk.",
        L"Güncellemeleri denetle", L"En güncel sürümü kullanıyorsunuz.", L"Güncellemeler denetlenemedi.", L"Bu sihirbaz MemLess v1.0.0'ı yükleyecektir.\r\n\r\nDil ve hedef klasörü seçip Kur'a tıklayın.", L"Kurulum Tamamlandı", L"MemLess bilgisayarınıza kuruldu.",
        L"MemLess'i indirip kurduğunuz için teşekkür ederiz!\r\n\r\nMemLess belleğinizi hızlı ve temiz tutmaya hazır.", L"MemLess'i Aç", L"Açılıştan sonra otomatik başlat", L"Bitir", L"MemLess Kuruluyor", L"Lütfen MemLess kurulurken bekleyin.",
        L"Çalışan MemLess işlemleri durduruluyor...", L"Program dosyaları çıkarılıyor...", L"Ayarlar ve kaldırıcı yapılandırılıyor...", L"Kurulum tamamlanıyor...", L"MemLess Kaldır", L"MemLess bilgisayarınızdan kaldırılsın mı?",
        L"MemLess kaldırıldı.", L"Tema:", L"Açık", L"Koyu"
    },
    /* 29: Ukrainian */
    {
        L"&Дія", L"&Монітор", L"&Налаштування", L"&Довідка", L"&Очистити пам'ять", L"&Вихід",
        L"&Про MemLess", L"Очистити пам'ять", L"\x25BE Деталі пам'яті", L"\x25B8 Деталі пам'яті", L"Область пам'яті", L"Використано",
        L"Вільно", L"Навантаження", L"Фізична RAM", L"Файл підкачки", L"Виділена пам'ять", L"Системний кеш",
        L"Сторінкове ядро", L"Несторінкове ядро", L"&Відкрити MemLess", L"Області очищення", L"Очищати вище", L"Очищати кожні",
        L"&Налаштування...", L"Вимкнено", L"Очищення", L"Автоочищення", L"Загальні", L"Трей",
        L"Про програму", L"Скинути", L"Назад", L"Області", L"Виключити процеси", L"Автоочищення",
        L"Очищати вище (%)", L"Кожні (хв)", L"Пауза у повному екрані", L"Гаряча клавіша", L"Очищення:", L"Загальні",
        L"Запускати з Windows", L"Запуск від Адміна", L"Запускати згорнутим", L"Підтверджувати очищення", L"Поверх усіх вікон", L"Сповіщення в треї",
        L"Мова:", L"Значок && Кольори", L"Стиль значка:", L"Суцільний фон", L"Прозорий текст", L"Шрифт:",
        L"Звичайний колір:", L"Попередження (%):", L"Критично (%):", L"Кліки миші", L"Лівий клік:", L"Середній клік:",
        L"Приклад: obs64.exe; game.exe", L"Відкрити / Сховати", L"Очистити пам'ять", L"Нічого", L"Конфіг && Інфо", L"* Потрібні права адміністратора.\n\nАвтоматичний запит UAC за потреби.",
        L"Відкрити MemLess.ini", L"Про MemLess", L"MemLess v1.0.0\nМенше пам'яті — вища продуктивність\n\nЛегка Win32 утиліта для Windows 7 SP1 - Windows 11", L"Не вибрано жодної області пам'яті.", L"Очистити вибрані області зараз?", L"Далі >",
        L"Встановити", L"Скасувати", L"Я приймаю умови ліцензійної угоди", L"Папка встановлення:", L"Огляд...", L"Параметри встановлення:",
        L"Ярлик на робочому столі", L"Ярлик у меню Пуск", L"Запустити MemLess після встановлення", L"Потрібно місця:\r\n~262 KB", L"MemLess успішно встановлено!", L"Ласкаво просимо до MemLess",
        L"Легкий оптимізатор та монітор пам'яті для Windows.", L"Ліцензійна угода", L"Ознайомтеся з ліцензією перед встановленням.", L"Параметри встановлення", L"Виберіть папку та компоненти.", L"Автоматично перевіряти оновлення",
        L"Оновлення MemLess", L"Доступна нова версія (%s) на GitHub!\n\nВідкрити сторінку завантаження?", L"Звільнено %s (%lu%% -> %lu%%)", L"Очищення пам'яті завершено.", L"Скинути всі налаштування?", L"%d хв.",
        L"Перевірити оновлення", L"Ви використовуєте останню версію.", L"Не вдалося перевірити оновлення.", L"Цей майстер встановить MemLess v1.0.0.\r\n\r\nВиберіть мову та папку, потім натисніть Встановити.", L"Встановлення завершено", L"MemLess успішно встановлено.",
        L"Дякуємо за завантаження та встановлення MemLess!\r\n\r\nПрограма готова підтримувати вашу пам'ять швидкою.", L"Відкрити MemLess", L"Автозапуск після завантаження", L"Готово", L"Встановлення MemLess", L"Зачекайте, триває встановлення MemLess.",
        L"Зупинка запущених процесів MemLess...", L"Розпакування файлів програми...", L"Налаштування параметрів...", L"Завершення встановлення...", L"Видалення MemLess", L"Видалити MemLess з комп'ютера?",
        L"MemLess видалено.", L"Тема:", L"Світла", L"Темна"
    },
    /* 30: Vietnamese */
    {
        L"&Hành động", L"&Giám sát", L"&Cài đặt", L"&Trợ giúp", L"&Dọn bộ nhớ", L"&Thoát",
        L"&Giới thiệu MemLess", L"Dọn bộ nhớ", L"\x25BE Chi tiết bộ nhớ", L"\x25B8 Chi tiết bộ nhớ", L"Vùng nhớ", L"Đã dùng",
        L"Còn trống", L"Tải", L"RAM vật lý", L"Tệp hoán đổi", L"Bộ nhớ cam kết", L"Bộ đệm hệ thống",
        L"Kernel phân trang", L"Kernel không phân trang", L"&Mở MemLess", L"Vùng cần dọn", L"Dọn khi vượt quá", L"Dọn mỗi",
        L"&Cài đặt...", L"Tắt", L"Dọn dẹp", L"Tự động", L"Chung", L"Khay hệ thống",
        L"Giới thiệu", L"Đặt lại", L"Quay lại", L"Vùng nhớ", L"Loại trừ tiến trình", L"Tự động dọn",
        L"Dọn trên (%)", L"Dọn mỗi (phút)", L"Tạm dừng khi toàn màn hình", L"Phím tắt", L"Dọn:", L"Chung",
        L"Khởi động cùng Windows", L"Chạy quyền Admin (bỏ qua UAC)", L"Thu nhỏ khi mở", L"Hỏi trước khi dọn", L"Luôn trên cùng", L"Thông báo khay",
        L"Ngôn ngữ:", L"Biểu tượng && Màu", L"Kiểu biểu tượng:", L"Hộp đặc", L"Chữ trong suốt", L"Phông chữ:",
        L"Màu bình thường:", L"Cảnh báo (%):", L"Nguy hiểm (%):", L"Nhấp chuột", L"Chuột trái:", L"Chuột giữa:",
        L"Ví dụ: obs64.exe; game.exe", L"Mở / Ẩn", L"Dọn bộ nhớ", L"Không làm gì", L"Cấu hình && Thông tin", L"* Cần quyền Quản trị viên.\n\nTự động yêu cầu UAC khi cần.",
        L"Mở MemLess.ini", L"Giới thiệu MemLess", L"MemLess v1.0.0\nÍt bộ nhớ hơn, hiệu năng cao hơn\n\nTiện ích Win32 gọn nhẹ cho Windows 7 SP1 - Windows 11", L"Chưa chọn vùng nhớ nào trong Cài đặt.", L"Dọn các vùng nhớ đã chọn ngay bây giờ?", L"Tiếp >",
        L"Cài đặt", L"Hủy", L"Tôi đồng ý với các điều khoản của Giấy phép", L"Thư mục đích:", L"Duyệt...", L"Chọn tùy chọn cài đặt:",
        L"Tạo lối tắt trên Desktop", L"Tạo lối tắt trong Start Menu", L"Mở MemLess sau khi cài xong", L"Dung lượng cần:\r\n~262 KB", L"Đã cài đặt MemLess thành công!", L"Chào mừng đến với MemLess",
        L"Công cụ tối ưu & giám sát bộ nhớ gọn nhẹ cho Windows.", L"Thỏa thuận giấy phép", L"Vui lòng xem điều khoản trước khi cài đặt MemLess.", L"Tùy chọn cài đặt", L"Chọn thư mục và tính năng bạn muốn cài đặt.", L"Tự động kiểm tra cập nhật",
        L"Cập nhật MemLess", L"Đã có phiên bản mới (%s) trên GitHub!\n\nMở trang tải xuống ngay?", L"Đã giải phóng %s (%lu%% -> %lu%%)", L"Đã dọn dẹp bộ nhớ xong.", L"Khôi phục toàn bộ cài đặt mặc định?", L"%d phút",
        L"Kiểm tra cập nhật", L"Bạn đang dùng phiên bản mới nhất.", L"Không thể kiểm tra cập nhật.", L"Trình hướng dẫn này sẽ cài đặt MemLess v1.0.0.\r\n\r\nChọn ngôn ngữ và thư mục đích bên dưới rồi nhấn Cài đặt.", L"Cài đặt hoàn tất", L"MemLess đã được cài đặt trên máy tính của bạn.",
        L"Cảm ơn bạn đã tải và cài đặt MemLess!\r\n\r\nMemLess đã sẵn sàng giữ cho bộ nhớ Windows luôn nhanh và sạch.", L"Mở MemLess", L"Tự động khởi chạy sau khi bật máy", L"Hoàn tất", L"Đang cài đặt MemLess", L"Vui lòng đợi trong khi cài đặt MemLess.",
        L"Đang dừng các tiến trình MemLess đang chạy...", L"Đang giải nén tệp chương trình...", L"Đang cấu hình thiết lập & gỡ cài đặt...", L"Đang hoàn tất cài đặt...", L"Gỡ cài đặt MemLess", L"Gỡ cài đặt MemLess khỏi máy tính?",
        L"Đã gỡ cài đặt MemLess.", L"Giao diện:", L"Sáng", L"Tối"
    }
};

static WCHAR g_iniOverrideBuf[STR_KEY_COUNT][128];
static BOOL  g_hasIniOverride[STR_KEY_COUNT];

static void LoadExternalIniOverrides(LPCWSTR langName)
{
    WCHAR exePath[MAX_PATH], iniPath[MAX_PATH], *slash;
    int i;

    ZeroMemory(g_hasIniOverride, sizeof(g_hasIniOverride));
    if (!langName) return;

    GetModuleFileNameW(NULL, exePath, MAX_PATH);
    slash = wcsrchr(exePath, L'\\');
    if (!slash) return;
    *(slash + 1) = L'\0';
    _snwprintf(iniPath, MAX_PATH, L"%si18n\\%s.ini", exePath, langName);
    iniPath[MAX_PATH - 1] = L'\0';

    if (GetFileAttributesW(iniPath) == INVALID_FILE_ATTRIBUTES)
        return;

    for (i = 0; i < STR_KEY_COUNT; i++) {
        WCHAR key[16];
        DWORD len;
        _snwprintf(key, 16, L"S%d", i);
        len = GetPrivateProfileStringW(L"Strings", key, L"", g_iniOverrideBuf[i], 128, iniPath);
        if (len > 0) {
            g_hasIniOverride[i] = TRUE;
        }
    }
}

LPCWSTR I18N_GetLanguageName(int idx)
{
    if (idx < 0 || idx >= I18N_LANG_COUNT) return kLangNames[0];
    return kLangNames[idx];
}

int I18N_FindLanguage(LPCWSTR name)
{
    int i;
    if (!name || !name[0]) return 0;
    for (i = 0; i < I18N_LANG_COUNT; i++) {
        if (_wcsicmp(name, kLangNames[i]) == 0)
            return i;
    }
    return 0;
}

void I18N_SetLanguage(int idx)
{
    if (idx < 0 || idx >= I18N_LANG_COUNT) idx = 0;
    g_langIdx = idx;
    LoadExternalIniOverrides(kLangNames[idx]);
}

int I18N_GetLanguage(void)
{
    return g_langIdx;
}

LPCWSTR I18N_Get(I18nKey key)
{
    if (key < 0 || key >= STR_KEY_COUNT) return L"";
    if (g_hasIniOverride[key]) return g_iniOverrideBuf[key];
    if (g_langIdx >= 0 && g_langIdx < I18N_LANG_COUNT && kTranslations[g_langIdx][key])
        return kTranslations[g_langIdx][key];
    return kTranslations[0][key];
}
