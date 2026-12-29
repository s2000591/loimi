# Loimin kääntäminen omalla Windows-koneella

Tarvitset Gitin, CMake 3.24:n tai uudemman sekä Visual Studio 2022:n tai sen Build Tools -työkalut. Valitse asennuksessa **Desktop development with C++**, MSVC x64 ja Windows SDK. Sulje paikallisesti käännetty Loimi ennen seuraavaa käännöstä. Skripti ei sulje ohjelmaa puolestasi.

CMakea ei tarvitse lisätä PATHiin. Loimi etsii sitä ensin PATHista, sitten Visual Studion ja Build Toolsin asennuksista sekä CMaken tavallisista asennuskansioista. Jos sopivaa CMakea ja CTestiä ei löydy, lisää Visual Studio Installerissa **C++ CMake tools for Windows** tai suorita `winget install -e --id Kitware.CMake`. Avaa BAT uudelleen.

## Kaksoisnapsautus

Lataa [Loimi.bat](https://github.com/s2000591/loimi/raw/refs/heads/main/Loimi.bat) ja säilytä se esimerkiksi työpöydällä. Tarkista tiedostopääte. Ohjelma käyttää PowerShell 7:ää tai Windows PowerShelliä. RemoteSigned koskee vain käynnistettyä prosessia. BAT ei muuta koneen pysyvää asetusta.

Kaksoisnapsautus hakee ensimmäisellä kerralla Git-kopion kansioon `C:\dev\loimi`. Jatkossa sama komento päivittää main-haaran, kääntää, testaa ja käynnistää. Myös build käyttää samaa kansiota. Komennot local ja test käyttävät BATin omaa Git-kopiota, jos BAT sijaitsee Loimin lähdekoodin juuressa. Virhetilanteessa lue ikkunan teksti ennen sulkemista.

| Komento komentokehotteessa | Toiminto |
| --- | --- |
| Loimi.bat | Päivitys, käännös, testit ja käynnistys |
| Loimi.bat local | Käännä nykyinen haara ilman päivitystä ja käynnistä |
| Loimi.bat build | Päivitä ja testaa, jätä ohjelma suljetuksi |
| Loimi.bat test | Aja nopea mallien testi ilman täyttä koontia |

## Ensimmäinen kerta PowerShellissä

```powershell
git clone https://github.com/s2000591/loimi.git "C:\dev\loimi"
Set-Location "C:\dev\loimi"
.\Build.ps1
```

Jos sinulla on jo Loimin Git-kopio, siirry sen juureen ja hae uusi skripti komennolla `git pull --ff-only`. Ensimmäinen koonti tarvitsee verkkoa riippuvuuksien hakemiseen. Mukana ovat äänimoottori ja JUCE, joten ensimmäinen käännös voi kestää pitkään.

## Uusi versio

```powershell
& "C:\dev\loimi\Build.ps1" -Update
```

Päivitys sallii vain puhtaan main-haaran ja eteenpäin siirtyvän päivityksen. Paikalliset muutokset pysäyttävät sen. Ilman -Update-valintaa skripti kääntää juuri nyt valitun haaran. Se ei vaihda haaraa eikä yhdistä rinnakkaistyötä. Erillinen prototyyppi käännetään sen omien ohjeiden mukaan.

Säilytä build ja vendor paikallaan. Visual Studio käyttää jo käännetyt osat uudelleen. Pääohjelma on build/Loimi_artefacts/Release/Loimi.exe. Testit ajetaan aina ennen automaattista käynnistystä. Käynnistys ei asenna tai korvaa muita Loimi-kopioita.

| Valinta | Milloin käyttää |
| --- | --- |
| -NoLaunch | Käännä ja testaa avaamatta ohjelmaa |
| -Jobs 2 | Vähennä rinnakkaisia käännöstöitä, jos muisti käy vähiin |
| -Reconfigure | Muodosta CMake-projekti uudestaan, esimerkiksi riippuvuuksien vaihtuessa |
| -QuickTest | Käännä ja testaa vain patternit, tracker ja sovitus ilman JUCEa ja Tracktionia |

Paikallinen oletus ajaa kolme mallin testiä. Jos vendor/muuntaja/Source sisältää Muuntajan lähteet jo määritysvaiheessa, käännös ottaa mukaan myös VST3-testit. GitHubin Windows-testi hakee omat Muuntaja-lähteensä. Tavalliseen käyttöön riittää asennettu VST3-soitin.

Loimi 0.2.0:n ensimmäisessä ZIPissä ei ole vielä tätä skriptiä. Sen lähdekoodi on koottavissa purkamalla loimi.tar.gz ja ajamalla README:n CMake-komennot ilman riippuvuuksien latausta. Päivityksiä varten käytä mieluummin pysyvää Git-kopiota.
