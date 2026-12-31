# Loimi 0.16.0 · Palautuskopiot ja diagnostiikka

## Kun Loimi sulkeutuu kesken työn

1. Käynnistä Loimi. Valitse tiedostovalikosta **Avaa palautuskopio** tai hae Ctrl+K:lla sanaa **palautus**.
2. Valitse kappaleen nimen mukaan alkava kansio ja sieltä viimeisin toimiva .loimi-tiedosto. Nimeämättömät työt ovat kansioissa Uusi-… Lajittele tarvittaessa muokkausajan mukaan.
3. Tarkista kappale ja paina Ctrl+S. Palautettu projekti kysyy uuden tallennuspaikan. Valitse paikka palautuskansion ulkopuolelta ja säilytä alkuperäinen, kunnes olet kuunnellut palautetun version.

Kopiot ovat Windowsissa käyttäjäkohtaisessa kansiossa %APPDATA%/Loimi/Palautus. Samaa nimeä eri hakemistoissa käyttävät projektit erotetaan polun perusteella. Loimi pitää viisi uusinta automaattikopiota projektipolkua kohti. Jokainen nimeämätön työ saa oman kansionsa. Vanhat kansiot jäävät levylle, vaikka sulkisit työn tallentamatta. Voit poistaa tarpeettomat palautuskansiot itse Loimen ollessa suljettuna.

## Milloin kopio syntyy?

Loimi tarkistaa muuttuneen työn noin kahden minuutin välein. Toisto, äänitys, lisäämätön MIDI-otto, kuviovaraston esikuuntelu, avoin modaalinen ikkuna tai hiiren painallus siirtävät kopiointia. Työ tallennetaan seuraavassa sopivassa kohdassa. Kopio ei kuittaa käsintallennusta. Tavutarkasti edellistä vastaavaa kopiota ei pidetä kahteen kertaan saman istunnon aikana.

**Pitkä yhtäjaksoinen toisto voi lykätä kopiota pitkään.** Tallenna myös itse Ctrl+S:llä. Kopio ei sisällä WAV-lähdetiedostoja, asentamattomia plugineja eikä kumoushistoriaa. Säilytä lähdetiedostot ja erillinen varmuuskopio. Palautuksessa käytetään samaa latausta kuin normaalisti, joten puuttuva VST3 voi edelleen estää avaamisen.

## Ctrl+K → Diagnostiikka

Näet prosessin yksityisen muistin, Windows-kahvojen määrän, trackerin kumousaskeleet, viimeksi uudelleen lasketut MIDI-sijoitukset ja viimeisen automaattikopion polun. Muistin luku sisältää myös ladatut pluginit. Se ei ole äänipuskurin kuormitusmittari.

Jos epäilet muistivuotoa, vertaa samaa tilannetta useita kertoja. Avaa tallennettu projekti, avaa ja sulje samat editorit, palaa tyhjään projektiin ja toista. Kirjaa lukemat aina samassa vaiheessa. Yksittäinen suuri lukema ei vielä osoita vuotoa.

## Kehittäjän testit

- tests/StabilityTest.cpp vertaa välimuistia täyteen laskentaan 2 000 muokkauksen sekä 128 kumouksen ja palautuksen aikana. Mukana on reitityksiä, siirtoja, mykistyksiä, rytmikiertoja, sointuja ja epäonnistuva kumous.
- .github/workflows/memory.yml ajaa CMake-ytimen testit Linuxissa Clangin osoite-, vuoto- ja UB-tarkistuksin. Nämä eivät kata Windowsin plugini-isäntää.
- tests/EditorTest.h vaihtaa testisoitinta, poistaa ja lisää efektin, kirjoittaa kopion ja lataa sen uuteen sessioon 16 kierroksella. Testi tarkistaa myös nimeämättömän työn ja viiden kopion kierron. Windowsin test.log näyttää yksityisen muistin ennen viestijonon käsittelyä ja sen jälkeen sekä kahvat. Viidennen kierroksen ja viimeistä kierrosta seuraavan 15 sekunnin levon välillä sallitaan enintään 64 MiB kasvua ja 32 lisäkahvaa. Nämä ovat karkean regression rajoja. Pienet vuodot ja ulkopuoliset pluginit edellyttävät pidempää profilointia.
- Seuraava laitetesti tehdään kertakäyttöisellä projektilla. Varmista kopion synty diagnostiikasta, päätä prosessi tallentamatta ja palauta uuteen tiedostoon. Tarkista nuotit, automaatio, WAV-viitteet ja VST3-tila. Toista yksi pitkä kierto ja varmista, että pysäytys sallii odottaneen tallennuksen.

[0.16.0:n testitulokset ja mittausmenetelmät](34-testitulokset-016.md)
