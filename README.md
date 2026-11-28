# Arab Island Roleplay

سيرفر حياة واقعية عربي على GTA San Andreas للجوال (SA-MP / open.mp).

## للاعبين: كيف تلعب

1. حمّل **ArabIslandRP.apk** من [آخر إصدار](https://github.com/basha-egypt/arab-island-rp/releases/latest) وثبّته.
2. افتح التطبيق. أول مرة بيحمّل ملفات اللعبة، وينزّل بس الملفات اللي تناسب جوالك.
3. اكتب اسم شخصيتك بالشكل `Ahmed_Ali`.
4. اتصل بشبكة السيرفر على **Radmin VPN**، واضغط **العب الآن**.

التطبيق يتحدث من نفسه: لو نزل إصدار جديد أو مودات جديدة، بيقول لك أو ينزّلها تلقائياً.

## محتوى المستودع

| المجلد | وش فيه |
|---|---|
| `server/gamemodes/src` | كود السيرفر (Pawn)، مقسم لملفات حسب كل نظام |
| `server/tools/build-gamemode.ps1` | يحوّل الكود للترميز العربي (Windows-1256) ويعمل له compile |
| `mods/` | مودات السيارات والشخصيات (اقرأ `mods/README.md`) |
| `tools/pack-mods.ps1` | يجمع المودات في ملف `mods.img` |
| `tools/publish-release.ps1` | يبني كل شي وينشر إصدار جديد على GitHub |
| `.github/workflows/build.yml` | يتأكد إن السيرفر والمودات تنبني صح مع كل تعديل |

## لصاحب السيرفر: نشر إصدار جديد

```powershell
powershell -ExecutionPolicy Bypass -File tools\publish-release.ps1 -Version 1.0.1 -Apk C:\path\ArabIslandRP.apk -Qawno C:\path\open.mp\Server\qawno
```

السكربت يسوي هذي الخطوات بالترتيب:
1. يبني الـ gamemode.
2. يجمع المودات في `mods.img`.
3. يجهز `arab-rp-server.zip`.
4. يكتب `manifest.json`، وفيه بصمات SHA-256 للملفات.
5. ينشر الإصدار.

**ملاحظات مهمة:**
- قبل ما تبني الـ APK الجديد، لازم تزيد `versionCode` داخله، عشان التطبيقات القديمة تعرف إن فيه تحديث.
- ملفات GTA الأصلية **مو** داخل هذا المستودع، لأنها ملك Rockstar Games. التطبيق يحمّلها من مصدرها.
