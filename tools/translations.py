# -*- coding: utf-8 -*-
# UI translations of the mod. Columns: English (key), Turkish, French, German, Arabic,
# Traditional Chinese, Simplified Chinese. tools/gen_lang.py turns this into src/lang_table.inc.
# Keep printf specifiers (%d, %s, %.1f, %%) identical in every column.

ROWS = [
# --- header / general
("● Scanning game data...", "● Oyun yapısı taranıyor...", "● Analyse des données du jeu...", "● Spieldaten werden gelesen...", "● جارٍ فحص بيانات اللعبة...", "● 正在掃描遊戲資料...", "● 正在扫描游戏数据..."),
("● Waiting for character (enter the game)", "● Karakter bekleniyor (oyuna girin)", "● En attente du personnage (entrez dans le jeu)", "● Warte auf Charakter (Spiel betreten)", "● بانتظار الشخصية (ادخل إلى اللعبة)", "● 等待角色（請進入遊戲）", "● 等待角色（请进入游戏）"),
("● Connected: %s", "● Bağlandı: %s", "● Connecté : %s", "● Verbunden: %s", "● متصل: %s", "● 已連線：%s", "● 已连接：%s"),
# --- tabs
("Console", "Konsol", "Console", "Konsole", "وحدة التحكم", "主控台", "控制台"),
("Status", "Durum", "État", "Status", "الحالة", "狀態", "状态"),
("Settings", "Ayarlar", "Paramètres", "Einstellungen", "الإعدادات", "設定", "设置"),
# --- multipliers tab
("Gold", "Altın", "Or", "Gold", "الذهب", "金幣", "金币"),
("Combat", "Savaş", "Combat", "Kampf", "القتال", "戰鬥", "战斗"),
("Movement", "Hareket", "Déplacement", "Bewegung", "الحركة", "移動", "移动"),
("Movement speed", "Hareket hızı", "Vitesse de déplacement", "Bewegungsgeschwindigkeit", "سرعة الحركة", "移動速度", "移动速度"),
("reset", "sıfırla", "réinit.", "zurücksetzen", "إعادة", "重設", "重置"),
# --- cheats tab
("World", "Dünya", "Monde", "Welt", "العالم", "世界", "世界"),
# --- convenience tab
("Camera", "Kamera", "Caméra", "Kamera", "الكاميرا", "鏡頭", "镜头"),
("Camera distance", "Kamera uzaklığı", "Distance de la caméra", "Kameraabstand", "مسافة الكاميرا", "鏡頭距離", "镜头距离"),
("Enemies", "Düşmanlar", "Ennemis", "Gegner", "الأعداء", "敵人", "敌人"),
("Save", "Kaydet", "Enregistrer", "Speichern", "حفظ", "儲存", "保存"),
("Go", "Git", "Aller", "Los", "اذهب", "前往", "前往"),
("Interface", "Arayüz", "Interface", "Oberfläche", "الواجهة", "介面", "界面"),
("DPS meter", "DPS ölçer", "Compteur de DPS", "DPS-Messer", "عداد الضرر في الثانية", "DPS 計量器", "DPS 计量器"),
("Total", "Toplam", "Total", "Gesamt", "الإجمالي", "總計", "总计"),
# --- console tab
("off", "kapalı", "désactivé", "aus", "إيقاف", "關閉", "关闭"),
("Apply", "Uygula", "Appliquer", "Anwenden", "تطبيق", "套用", "应用"),
("Run", "Çalıştır", "Exécuter", "Ausführen", "تشغيل", "執行", "执行"),
# --- status tab
("ready", "hazır", "prêt", "bereit", "جاهز", "就緒", "就绪"),
("waiting", "bekleniyor", "en attente", "wartet", "بالانتظار", "等待中", "等待中"),
("no", "yok", "non", "nein", "لا", "無", "无"),
("not found", "bulunamadı", "introuvable", "nicht gefunden", "غير موجود", "找不到", "找不到"),
("Current", "Güncel", "Actuel", "Aktuell", "الحالي", "目前", "当前"),
# --- messages
# --- settings tab
("Language", "Dil", "Langue", "Sprache", "اللغة", "語言", "语言"),
("Panel", "Panel", "Panneau", "Panel", "اللوحة", "面板", "面板"),
("Reset panel position", "Panel konumunu sıfırla", "Réinitialiser la position du panneau", "Panelposition zurücksetzen", "إعادة ضبط موضع اللوحة", "重設面板位置", "重置面板位置"),
("Drag the panel by its title bar. It always stays inside the screen that shows the game.", "Paneli başlık çubuğundan sürükleyin. Panel her zaman oyunun gösterildiği ekranın içinde kalır.", "Faites glisser le panneau par sa barre de titre. Il reste toujours dans l'écran du jeu.", "Ziehe das Panel an der Titelleiste. Es bleibt immer innerhalb des Spielbildschirms.", "اسحب اللوحة من شريط العنوان. تبقى دائمًا داخل الشاشة التي تعرض اللعبة.", "拖曳標題列即可移動面板。面板始終保持在顯示遊戲的螢幕內。", "拖动标题栏即可移动面板。面板始终保持在显示游戏的屏幕内。"),
# --- mod loader
("Mods", "Modlar", "Mods", "Mods", "المودات", "模組", "模组"),
("Developer", "Geliştirici", "Développeur", "Entwickler", "المطوّر", "開發者", "开发者"),
("Mod loader %s — %d mod(s)", "Mod yükleyici %s — %d mod", "Chargeur de mods %s — %d mod(s)", "Mod-Loader %s — %d Mod(s)", "مُحمّل المودات %s — %d مود", "模組載入器 %s — %d 個模組", "模组加载器 %s — %d 个模组"),
("Reload mods", "Modları yeniden yükle", "Recharger les mods", "Mods neu laden", "إعادة تحميل المودات", "重新載入模組", "重新加载模组"),
("Reads every mod.json again. Values changed by mods go back to the game's original first.", "Tüm mod.json dosyalarını yeniden okur. Modların değiştirdiği değerler önce oyunun orijinaline döner.", "Relit chaque mod.json. Les valeurs modifiées par les mods reviennent d'abord à l'original du jeu.", "Liest jede mod.json neu ein. Von Mods geänderte Werte kehren zuerst zum Originalwert des Spiels zurück.", "يعيد قراءة كل ملفات mod.json. تعود القيم التي غيّرتها المودات أولًا إلى قيمة اللعبة الأصلية.", "重新讀取所有 mod.json。模組修改過的數值會先恢復為遊戲原值。", "重新读取所有 mod.json。模组修改过的数值会先恢复为游戏原值。"),
("Open mods folder", "Mod klasörünü aç", "Ouvrir le dossier des mods", "Mod-Ordner öffnen", "فتح مجلد المودات", "開啟模組資料夾", "打开模组文件夹"),
("No mods installed. Put a mod folder (with its mod.json) into the Mods folder and press Reload mods.", "Yüklü mod yok. Bir mod klasörünü (mod.json dosyasıyla) Mods klasörüne koyup Modları yeniden yükle'ye basın.", "Aucun mod installé. Placez un dossier de mod (avec son mod.json) dans le dossier Mods puis cliquez sur Recharger les mods.", "Keine Mods installiert. Lege einen Mod-Ordner (mit mod.json) in den Ordner Mods und klicke auf Mods neu laden.", "لا توجد مودات مثبّتة. ضع مجلد المود (مع ملف mod.json) في مجلد Mods ثم اضغط إعادة تحميل المودات.", "尚未安裝模組。請將模組資料夾（含 mod.json）放入 Mods 資料夾，再按「重新載入模組」。", "尚未安装模组。请将模组文件夹（含 mod.json）放入 Mods 文件夹，再点击“重新加载模组”。"),
("Allow native code (plugin DLL)", "Native koda izin ver (eklenti DLL)", "Autoriser le code natif (DLL de plugin)", "Nativen Code erlauben (Plugin-DLL)", "السماح بالشيفرة الأصلية (ملف DLL للإضافة)", "允許原生程式碼（外掛 DLL）", "允许原生代码（插件 DLL）"),
("This mod contains a program file. Only allow it if you trust its author: native code can do anything on your PC.", "Bu mod bir program dosyası içeriyor. Sadece yapımcısına güveniyorsan izin ver: native kod bilgisayarında her şeyi yapabilir.", "Ce mod contient un fichier programme. Autorisez-le seulement si vous faites confiance à son auteur : le code natif peut tout faire sur votre PC.", "Dieser Mod enthält eine Programmdatei. Erlaube sie nur, wenn du dem Autor vertraust: nativer Code kann auf deinem PC alles tun.", "يحتوي هذا المود على ملف برنامج. اسمح به فقط إذا كنت تثق بصانعه: الشيفرة الأصلية تستطيع فعل أي شيء على حاسوبك.", "此模組包含程式檔。僅在信任作者時允許：原生程式碼可以在你的電腦上做任何事。", "此模组包含程序文件。仅在信任作者时允许：原生代码可以在你的电脑上做任何事。"),
("(loaded)", "(yüklendi)", "(chargé)", "(geladen)", "(مُحمّل)", "（已載入）", "（已加载）"),
("Hotkeys: %s", "Kısayollar: %s", "Raccourcis : %s", "Tastenkürzel: %s", "اختصارات: %s", "快捷鍵：%s", "快捷键：%s"),
("Details", "Ayrıntılar", "Détails", "Details", "التفاصيل", "詳細資訊", "详细信息"),
("Clear", "Temizle", "Effacer", "Leeren", "مسح", "清除", "清除"),
("Inspect and change the running game. Commands: find <Class>, props <target> [filter], get/set <target> <prop> [value], sig <Class> <Function>, call <target> <Function> [p=v], attrs [filter], pos, tp x y z, exec <console>, names <text>, dump <package>. Targets: pawn, pc, ps, world, cdo:Class, first:Class, near:Class, idx:N, a.b.c", "Çalışan oyunu incele ve değiştir. Komutlar: find <Sınıf>, props <hedef> [filtre], get/set <hedef> <özellik> [değer], sig <Sınıf> <Fonksiyon>, call <hedef> <Fonksiyon> [p=d], attrs [filtre], pos, tp x y z, exec <konsol>, names <metin>, dump <package>. Hedefler: pawn, pc, ps, world, cdo:Sınıf, first:Sınıf, near:Sınıf, idx:N, a.b.c", "Inspecter et modifier le jeu en cours. Commandes : find <Classe>, props <cible> [filtre], get/set <cible> <prop> [valeur], sig <Classe> <Fonction>, call <cible> <Fonction> [p=v], attrs [filtre], pos, tp x y z, exec <console>, names <texte>, dump <package>. Cibles : pawn, pc, ps, world, cdo:Classe, first:Classe, near:Classe, idx:N, a.b.c", "Laufendes Spiel untersuchen und ändern. Befehle: find <Klasse>, props <Ziel> [Filter], get/set <Ziel> <Eigenschaft> [Wert], sig <Klasse> <Funktion>, call <Ziel> <Funktion> [p=w], attrs [Filter], pos, tp x y z, exec <Konsole>, names <Text>, dump <package>. Ziele: pawn, pc, ps, world, cdo:Klasse, first:Klasse, near:Klasse, idx:N, a.b.c", "افحص اللعبة الجارية وعدّلها. الأوامر: find <Class>، props <target> [filter]، get/set <target> <prop> [value]، sig <Class> <Function>، call <target> <Function> [p=v]، attrs [filter]، pos، tp x y z، exec <console>، names <text>، dump <package>. الأهداف: pawn، pc، ps، world، cdo:Class، first:Class، near:Class، idx:N، a.b.c", "檢查並修改執行中的遊戲。指令：find <類別>、props <目標> [篩選]、get/set <目標> <屬性> [值]、sig <類別> <函式>、call <目標> <函式> [p=v]、attrs [篩選]、pos、tp x y z、exec <主控台>、names <文字>、dump <package>。目標：pawn、pc、ps、world、cdo:類別、first:類別、near:類別、idx:N、a.b.c", "检查并修改运行中的游戏。指令：find <类>、props <目标> [筛选]、get/set <目标> <属性> [值]、sig <类> <函数>、call <目标> <函数> [p=v]、attrs [筛选]、pos、tp x y z、exec <控制台>、names <文本>、dump <package>。目标：pawn、pc、ps、world、cdo:类、first:类、near:类、idx:N、a.b.c"),
# --- loader 1.0 (split)
("Enable mods", "Modları etkinleştir", "Activer les mods", "Mods aktivieren", "تفعيل المودات", "啟用模組", "启用模组"),
("Switches every mod off at once; the game's own values come back.", "Tüm modları tek seferde kapatır; oyunun kendi değerleri geri gelir.", "Désactive tous les mods d'un coup ; les valeurs du jeu reviennent.", "Schaltet alle Mods auf einmal aus; die Werte des Spiels kehren zurück.", "يوقف كل المودات دفعة واحدة؛ تعود قيم اللعبة الأصلية.", "一次關閉所有模組；遊戲原本的數值會恢復。", "一次关闭所有模组；游戏原本的数值会恢复。"),
("This mod needs \"Allow native code\" to run.", "Bu modun çalışması için \"Native koda izin ver\" işaretlenmeli.", "Ce mod a besoin de « Autoriser le code natif » pour fonctionner.", "Dieser Mod braucht „Nativen Code erlauben“, um zu laufen.", "يحتاج هذا المود إلى تفعيل \"السماح بالشيفرة الأصلية\" ليعمل.", "此模組需要勾選「允許原生程式碼」才能執行。", "此模组需要勾选“允许原生代码”才能运行。"),
]
