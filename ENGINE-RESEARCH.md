# تدقيق محرك المتصفح — 2026-12-02

## النتيجة الحالية

حجم CHLOME الحالي يقارب 6MB لأنه native shell وقارئ HTTP محدود، وليس محرك متصفح. إضافة ملفات عشوائية للوصول إلى 300MB لا تضيف HTML5 أو JavaScript أو TLS ولا تحل المشكلة.

ظهر مستودع حديث باسم OrbisWeb يدّعي أنه متصفح PS4 مبني على WPE WebKit 2.54.2. لم يتم اعتماد هذا الادعاء بعد؛ يلزم فحص المصدر، الاعتماديات، التعديلات، الترخيص، وسلسلة البناء قبل دمجه في CHLOME.

## المصادر التي تحتاج تدقيقاً

- OrbisWeb: https://github.com/iHaiDeeZ/OrbisWeb
  - README يدعي WPE WebKit 2.54.2 وJavaScriptCore JIT وWebAssembly وWebGL/WebGPU وHTTPS وتبويبات وتنزيلات.
  - الترخيص المعلن GPL-2.0-or-later.
  - README يذكر أن البناء يتم عبر ps4-kit وOpenOrbis، وأن تعديلات WebKit/Mesa/Dawn موجودة في `patches/`.
  - README يذكر اختباراً على PS4 Pro Firmware 14.00 وPS4 Firmware 13.52، وليس Firmware 11.02.
  - هذه معلومات من README فقط وليست إثباتاً مستقلاً للتشغيل.
  - URL خام README: https://raw.githubusercontent.com/iHaiDeeZ/OrbisWeb/main/README.md

- WPE WebKit supported hardware: https://wpewebkit.org/about/supported-hardware.html
  - التوثيق الرسمي يذكر Wayland وDRM/KMS وheadless عبر WPEPlatform منذ 2.54 على Mesa، مع منصات ARM وPC-style AMD/Intel الموثقة.
  - لا يذكر PS4 أو Orbis OS ضمن المنصات الموثقة في الصفحة.
  - لذلك يلزم port خاص للرسوميات/النظام، ولا يكفي ربط WPE WebKit العادي.

- OpenOrbis toolchain: https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain
  - يوفر headers وlibrary stubs وأدوات بناء homebrew، وليس محرك متصفح.
  - README يذكر اعتماديات toolchain مثل musl وlibcxx وSDL-PS4 وorbis-lib-gen، وأن بعض الرؤوس/stubs قد تحتاج تحديثاً.
  - roadmap يذكر أن دعم GPU ما زال ضمن roadmap، ما يزيد صعوبة نقل محرك كامل.

## قرار الدمج

لا يجوز إعلان CHLOME متصفحاً كاملاً أو دمج ملفات بحجم 300MB كحشو. المسار الصحيح هو تدقيق OrbisWeb وبناؤه فعلياً في بيئة مناسبة، ثم ربطه أو استخدامه كمرجع/مشروع منفصل مع احترام GPL واعتمادياته. إذا فشل البناء أو لم تتوفر ملفات المصدر والاعتماديات القابلة لإعادة التوزيع، يبقى CHLOME Native Shell ولا يُدّعى دعم JavaScript/TLS الكامل.
