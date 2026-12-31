<p align="center">
  <img src="Resources/Pointly.png" width="108" alt="Pointly">
</p>
<h1 align="center">Pointly</h1>
<p align="center">Animated mouse pointers for Mac and Windows<br>مؤشرات متحرّكة للعروض وتسجيل الشاشة</p>
<p align="center">
  <a href="#download">Download</a> ·
  <a href="#arabic">العربية</a> ·
  <a href="https://github.com/u7mad/Pointly/releases/download/v1.3.0/Pointly-PNG.mp4">6-second demo</a> ·
  <a href="Docs/Build.md">Build from source</a>
</p>

Choose a hand, a paw or a magic wand, or turn your own PNG into a pointer. Place the click point on the tip of a drawing, set its size and try it over any window. Use presentation mode to point at a button without pressing it.

## Download

**[Pointly 1.3.0](https://github.com/u7mad/Pointly/releases/tag/v1.3.0)**

| Platform | Install | Portable |
| --- | --- | --- |
| macOS 13+ · Apple Silicon and Intel | [Mac app (ZIP)](https://github.com/u7mad/Pointly/releases/download/v1.3.0/Pointly-macOS.zip) | |
| Windows 10/11 · Intel and AMD | [Setup x64](https://github.com/u7mad/Pointly/releases/download/v1.3.0/Pointly-Setup-x64.exe) | [EXE x64](https://github.com/u7mad/Pointly/releases/download/v1.3.0/Pointly-Windows-x64.exe) |
| Windows 10/11 · Arm | [Setup ARM64](https://github.com/u7mad/Pointly/releases/download/v1.3.0/Pointly-Setup-ARM64.exe) | [EXE ARM64](https://github.com/u7mad/Pointly/releases/download/v1.3.0/Pointly-Windows-ARM64.exe) |

Quit an older copy before installing. On Mac, unzip the app and move it to **Applications**. Windows Setup installs for the current user and offers a desktop shortcut. Use the menu bar or notification area to reopen Settings or quit.

The Mac app is ad hoc signed and has not been notarized by Apple. The Windows executables are unsigned. Your system may show a warning. [SHA-256 checksums](https://github.com/u7mad/Pointly/releases/download/v1.3.0/SHA256SUMS.txt) are available for the downloads.

## Turn a PNG into a pointer

<p align="center"><img src="Docs/Custom-PNG.png" width="680" alt="Pointly on macOS with a transparent arrow and its click point aligned to the tip"></p>

1. Open **Settings**. On Mac, choose the image tile at the far right of **General**. On Windows, open **Custom PNG**.
2. Select **Choose PNG** or drag a PNG onto the Mac editor. Try the [sample arrow](Resources/Sample.png).
3. Click or drag the marker to the exact pixel where a click should land. For the sample, use **X 14%** and **Y 5%**.
4. Adjust the size, opacity, rotation and horizontal reflection. The marker stays attached to the chosen point. The press animation and click ring can be switched on separately.
5. Show the pointer. To add a sound, choose **Custom PNG** in **Sound**. Use **Duplicate** to create a second sound profile without changing the first.

Pointly keeps a local copy and saves changes automatically. **Reset adjustments** keeps the image. **Remove** deletes Pointly’s copy and leaves the original file untouched. Use a PNG with visible pixels, up to 32 MiB, 8,192 pixels per side and 32 million pixels total. Pointly preserves the aspect ratio and limits its working image to 1,024 pixels on the longest side.

## Shortcuts

| Action | Mac | Windows |
| --- | --- | --- |
| Show or hide | Ctrl + Option + P | Ctrl + Alt + P |
| Presentation mode | Ctrl + Option + T | Ctrl + Alt + T |
| Point temporarily | Hold Ctrl + Option | Hold Ctrl + Left Alt |
| Built-in styles | Ctrl + Option + 1–9 | Ctrl + Alt + 1–9 |
| Custom PNG | Ctrl + Option + 0 | Ctrl + Alt + 0 |
| Leave presentation mode | Esc | Esc |
| Quit | Ctrl + Option + Q | Ctrl + Alt + Q |

The nine built-in styles are Tiny hand, Cat paw, Middle child, Classic arrow, Robot, Foam finger, Dragon, Sword and Magic wand. The sword leaves an arc at the click. The wand casts gold sparks. Pick sounds and set volume separately for each style. On Windows, custom sounds use mono or stereo PCM WAV, 8 or 16 bit, up to 15 seconds and 16 MiB. Mac accepts audio playable by the system.

Ordinary clicks pass through. Presentation mode and temporary pointing intercept clicks over the desktop. Test your presentation first, especially in exclusive full-screen apps and on protected system windows. If a recording includes a second arrow, check whether the recorder draws its own pointer.

<a id="arabic"></a>

## دليل الاستخدام بالعربية

حمّل [نسخة الماك](https://github.com/u7mad/Pointly/releases/download/v1.3.0/Pointly-macOS.zip) أو [مثبّت ويندوز لأجهزة Intel وAMD](https://github.com/u7mad/Pointly/releases/download/v1.3.0/Pointly-Setup-x64.exe) أو [مثبّت Windows on Arm](https://github.com/u7mad/Pointly/releases/download/v1.3.0/Pointly-Setup-ARM64.exe). أغلق النسخة السابقة قبل التحديث. على الماك فكّ الضغط وانقل التطبيق إلى مجلد التطبيقات. ملفات ويندوز غير موقّعة، ونسخة الماك موقّعة محليًا ولم توثّقها Apple، لذلك قد يظهر تنبيه من النظام.

1. من **General** على الماك اضغط أيقونة الصورة أقصى اليمين. على ويندوز افتح **Custom PNG**.
2. اضغط **Choose PNG** واختر صورتك. على الماك يمكنك أيضًا سحبها إلى المحرّر. جرّب [صورة السهم](Resources/Sample.png).
3. اسحب الدائرة إلى المكان الذي تريد أن تقع عنده النقرة. لرأس السهم التجريبي اضبط **X على 14%** و**Y على 5%**.
4. عدّل الحجم والشفافية والتدوير والانعكاس. يمكنك إيقاف حركة الضغط أو الحلقة كلًّا على حدة. اضغط زر إظهار المؤشر لتجربته.
5. لحفظ أكثر من صوت لنفس المؤشر، افتح **Sound** واختر الشكل ثم **Duplicate** لتسمية نسخة أخرى وتخصيصها. يحفظ التطبيق التعديلات تلقائيًا.

الصور والأصوات المستوردة محفوظة على جهازك. **Remove** يحذف نسخة التطبيق فقط. الحد الأقصى لصورة PNG هو 32 ميبيبايت و8192 بكسل لكل ضلع و32 مليون بكسل إجمالًا. تتوفّر الاختصارات في الجدول أعلاه ويمكن تغييرها من **Shortcuts**.

## Credits

Developed by أحمد (Ahmad) · made by a7mad · [GitHub @u7mad](https://github.com/u7mad) · [X @u7madx](https://x.com/u7madx)

The wand chime is a trimmed, lower-volume edit of the supplied Freesound Community recording `freesound_community-magic-wand-6214.mp3`. The background cursor setting on macOS follows the technique documented in [Simone3/mac-hide-cursor](https://github.com/Simone3/mac-hide-cursor). See [build and verification notes](Docs/Build.md) for platform limitations and tests.
