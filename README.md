# K55 Ljus

**Fast rött på full styrka** för det externa tangentbordet Corsair K55 RGB PRO. Välj en annan färg med ett klick eller ställ in en egen nyans. Alla fem zoner får samma färg.

[Ladda ner för Windows x64](https://github.com/NoCoderRandom/K55Ljus/releases/latest) · [Installationsfil](https://github.com/NoCoderRandom/K55Ljus/releases/latest/download/K55Setup.exe) · [English](#english) · [Deutsch](#deutsch) · [Français](#français)

## Kom igång

1. Avsluta iCUE om det körs. Om du vill ersätta iCUE vid inloggning, stäng av det i **Inställningar → Appar → Autostart**.
2. Kör **K55Setup.exe**. K55 Ljus startar direkt och sedan automatiskt när du loggar in i Windows.
3. Öppna **K55 Ljus** på skrivbordet eller klicka på den röda tangentbordsikonen vid klockan. Välj en av åtta färger, **Egen färg…** eller **Släck**.

Vill du prova utan installation kan du köra **K55Ljus.exe** direkt. Då skapas ingen autostart. Båda varianterna minns ditt senaste val. Standardfärgen vid första starten är röd, RGB (255, 0, 0).

## Byt språk

Klicka på **Språk** längst ned i fönstret eller högerklicka på tangentbordsikonen vid klockan. Ändringen syns direkt och sparas till nästa start. **Automatiskt** följer visningsspråket i Windows. Om språket saknas används engelska. Språk kan även väljas direkt i installationsprogrammet.

Dansk · Deutsch · English · Español · Français · Italiano · Nederlands · Norsk bokmål · Polski · Português · Suomi · Svenska

## Välj färg

Klicka på en färg eller öppna **Egen färg…** för att justera rött, grönt och blått med reglagen. Du kan också skriva en hexkod, exempelvis `#FF0000` för rött. Förhandsvisningen visar färgen innan du bekräftar med **OK**.

| Åtgärd | Resultat |
| --- | --- |
| Stäng fönstret med krysset | Färgen ligger kvar och programmet fortsätter vid klockan. |
| Högerklicka på ikonen och välj **Rött på full styrka** | Alla fem zoner blir röda igen. |
| Välj **Avsluta K55 Ljus** | Tangentbordet går tillbaka till sina inbyggda ljuseffekter. |
| Starta iCUE | K55 Ljus pausar när det upptäcker iCUE och försöker igen när iCUE har avslutats. |

## Kompatibilitet

Avsett för Windows 10/11 x64 och **Corsair K55 RGB PRO** med USB-id `1B1C:1BA4`. K55 RGB, PRO XT, CORE och andra modeller stöds inte. Programmet öppnar bara den här modellens styrgränssnitt `MI_01`, HID-sida `FF42`, användning `0001`. Det läser inga tangenttryckningar och styr inte datorns inbyggda tangentbord.

Programmet sköter enbart belysningen. Makron och andra iCUE-funktioner ingår inte. Indikatorn för Windows-lås och makroinspelning hålls släckt i ljusrapporten.

## Så fungerar det

Programmet använder Windows egna HID-funktioner. Det skickar en statisk färg till fem zoner, ställer in maximal ljusstyrka och kontrollerar nivån. På K55 RGB PRO motsvarar nivå 5 av 5 full styrka. Tangentbordet kan återgå till sin inbyggda effekt efter ungefär en minut. Därför skickar programmet en kort signal var 30:e sekund och kontrollerar läget. Det försöker återställa färgen när du ansluter tangentbordet igen eller väcker datorn.

Inga extra drivrutiner, nätverksanrop eller administratörsrättigheter behövs. Windows kan visa en varning om okänd utgivare eftersom filerna saknar digital signatur. Kontrollera filerna mot `SHA256SUMS.txt` på versionssidan.

## Installation och borttagning

Installationen gäller ditt Windows-konto. Programmet finns i `%LOCALAPPDATA%\Programs\K55Ljus`. Genvägen hamnar på skrivbordet. Autostarten heter **K55 Ljus** i `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`. Färgen och manuella språkval sparas som `Color` och `Language` i `HKCU\Software\K55Ljus`. Installationsprogrammet ändrar inga inställningar i iCUE.

Avinstallera via **Inställningar → Appar → Installerade appar → K55 Ljus**. Aktivera iCUE i Autostart igen om du vill använda det.

## Bygg från källkod

Installera MinGW-w64 för x64 med GCC och windres. Öppna PowerShell i projektmappen och kör

```powershell
.\build.ps1
```

Byggskriptet testar enhetsfiltret, färgrapporten, språkvalen och textbredderna utan att öppna någon enhet. Sedan skapar det programmet, installationsfilen och ZIP-paketet i `build`. Alla översättningar finns i `translations.inc` och byggs in i båda programmen. Det går att starta programmet utan fönster med `K55Ljus.exe /tray` och avsluta med `K55Ljus.exe /exit`.

## Protokollreferenser

Tack till utvecklarna bakom [ckb-next](https://github.com/ckb-next/ckb-next/blob/master/src/daemon/device_bragi.c), [OpenRGB](https://github.com/CalcProgrammer1/OpenRGB/blob/master/Controllers/CorsairPeripheralV2Controller/RGBController_CorsairV2Software.cpp) och [OpenLinkHub](https://github.com/jurkovic-nikola/OpenLinkHub/blob/main/src/devices/k55pro/k55pro.go) för dokumentation och exempel på kommunikation med Corsair-enheter. [Corsairs egen guide](https://help.corsair.com/hc/en-us/articles/360059987571-How-to-Customize-onboard-lighting-and-macros-on-the-K55-RGB-PRO-gaming-keyboard) beskriver tangentbordets inbyggda funktioner. K55 Ljus är ett fristående projekt.

## English

K55 Ljus is a small Windows x64 tray app for the **Corsair K55 RGB PRO** (USB `1B1C:1BA4`). It defaults to solid red at maximum brightness across all five zones and remembers your last choice. Quit iCUE first. Run **K55Setup.exe** for automatic startup at sign-in, or **K55Ljus.exe** on its own. Click the keyboard icon and use **Language** at the bottom of the window to choose from 12 languages. Right-click the icon and select **Red at full brightness** to restore red or **Exit K55 Ljus** to exit.

## Deutsch

Beenden Sie iCUE. Installieren Sie **K55Setup.exe**, damit K55 Ljus bei jeder Anmeldung automatisch startet. Sie können **K55Ljus.exe** auch direkt ausführen. Klicken Sie auf das Tastatursymbol neben der Uhr und wählen Sie unten im Fenster **Sprache → Deutsch**. Mit **Eigene Farbe…** können Sie die RGB-Werte oder einen Hex-Code eingeben.

## Français

Quittez iCUE. Lancez **K55Setup.exe** pour que K55 Ljus démarre à chaque ouverture de session, ou exécutez **K55Ljus.exe** sans installation. Cliquez sur l’icône du clavier près de l’horloge et choisissez **Langue → Français** en bas de la fenêtre. Sélectionnez **Couleur personnalisée…** pour saisir des valeurs RVB ou un code hexadécimal.
