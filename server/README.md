# سيرفر Arab Island RP (open.mp)

## التشغيل لأول مرة

1. **نزّل سيرفر open.mp لويندوز:** من [صفحة الإصدارات](https://github.com/openmultiplayer/open.mp/releases)، الإصدار `open.mp-win-x86.zip`، وفك الضغط.
2. **انسخ ملفات السيرفر:** انسخ مجلد `gamemodes` وملف `config.json` من `arab-rp-server.zip` فوق ملفات open.mp.
3. **غيّر كلمة سر RCON:** افتح `config.json` وغيّر `rcon.password` لكلمة سر طويلة.
4. **شغّل السيرفر:** شغّل `omp-server.exe`.
   - أول مرة، اسمح له في جدار الحماية (Windows Firewall).
   - تأكد إن البورت **7777 UDP** مفتوح.
5. **خلّ نفسك أدمن:** ادخل السيرفر من اللعبة، واكتب:
   ```
   /rcon login كلمة_السر
   /setadmin رقمك 3
   ```

## تعديل الكود

- الكود في `gamemodes/src`، وكل نظام في ملف لحاله داخل `arab/`:
  - `accounts` للحسابات.
  - `chat` للشات.
  - `job_delivery` لوظيفة التوصيل.
  - `admin` لأوامر الأدمن.
  - `mods` لقائمة المودات.
- اكتب بالعربي عادي، الملفات UTF-8.
- لما تخلص التعديل، ابنِ الكود بهذا الأمر:

```powershell
powershell -ExecutionPolicy Bypass -File tools\build-gamemode.ps1
```

السكربت يحوّل النصوص للترميز العربي اللي يفهمه التطبيق (Windows-1256)، وبعدها يطلع لك ملف `gamemodes/arab_rp.amx`. **لا تعمل compile للملفات مباشرة من qawno**، لأن العربي بيطلع رموز غريبة.

## إضافة وظيفة جديدة

1. انسخ `arab/job_delivery.inc` باسم جديد.
2. غيّر داخله:
   - الأرقام (المعرّفات).
   - مكان المقر.
   - السيارة.
   - النقاط.
   - الراتب.
3. أضف `#include` للملف الجديد في `arab_rp.pwn`.
4. نادِ دوال الملف الجديد من `OnPlayerCommandText` و`OnPlayerEnterCheckpoint`.

## الأوامر

- **للاعبين:**
  - `/help` يعرض قائمة الأوامر.
  - `/stats` يعرض معلوماتك.
  - `/me` و`/do` للرول بلاي.
  - `/b` للكلام خارج الرول.
  - `/s` للصراخ.
  - `/job` و`/work` و`/stopwork` و`/quitjob` لوظيفة التوصيل.
- **للأدمن:**
  - `/a` شات الأدمن.
  - `/goto` يوديك عند لاعب.
  - `/kick` يطرد لاعب.
  - `/veh` يطلع سيارة.
  - `/givemoney` يعطي فلوس.
  - `/setadmin` يعطي رتبة أدمن.
