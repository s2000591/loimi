# Vaakasuuntainen sovitus

Uudemman version veto- ja ryhmittelykomennot ovat [0.7.3-ohjeessa](20-kuviot-ja-soittimet.md).

Aloita suoraan trackerissa. Kirjoita kaikkien raitojen nuotit samaan 64 rivin osaan. Voit jatkaa näin koko kappaleen ajan. Paina **Sovitus** tai **Ctrl+G** nähdäksesi samat nuotit ja WAV-raidat aikajanalla. Yläreunan numerot ovat kappaleen osia, niiden alla ovat rivinumerot. Jokainen vaakaraita näyttää omien kuvioidensa numerot, toistot ja nuotit.

Kuvion yläreunassa näkyvät samalla rivillä alkavista nuoteista tunnistetut soinnut ja pisteen jälkeen käytetyt sävelet ilman oktaaveja. Esimerkiksi **01 +2   D   ·   D F# A** on kaksi puolisävelaskelta nostettu kuvio. Nuottikuva ja nimet seuraavat transponointia. Kapeissa kuvioissa näet valitun osan sävelet vasemmalla raidan nimen alla. Valitse **Raita: nimi → Raidan tyyppi → Rummut**, jos haluat vain rytmikuvan.

## Valitse, kuuntele ja siirrä

Napsauta MIDI-kuviota oikealla ja valitse **Avaa pianorullassa**. Raidan nimen päältä sama valinta avaa kyseisen raidan kuvion aktiivisesta osasta. **F3** avaa valitun kuvion suoraan. Linkitetyn kuvion muutokset kuuluvat kaikissa sen toistoissa. Valitse ensin **Irrota omaksi kopioksi**, jos haluat muokata vain yhtä kohtaa.

Napsauta osanumeroa ja sen jälkeen Shift pohjassa toista osanumeroa. Valinta kattaa kaikki välissä olevat osat ja raidat. Tumman alueen yläreunan viiva näyttää valinnan. Aikajana näyttää tahdin numeron ja minuutit sekä sekunnit. Yksi tahti on 16 riviä (4/4). Alareunassa näkyvät osanumerot, valinnan tahdit ja kesto sekä kokonaiskesto. **Sovita** palauttaa koko aikajanan näkyviin.

- **F6** kierrättää osaväliä, **F8** pysäyttää. **Kopioi** tai Ctrl+D lisää kopion heti valinnan perään. **Siirrä** vaihtaa valinnan paikkaa viereisen osan kanssa. Ctrl+Delete poistaa valitun osavälin. Ctrl+Z kumoaa ja Ctrl+Y palauttaa.
- **Osa: nimi** ja **Raita: nimi** avaavat nimen ja värin muokkauksen. Raitaa voi napsauttaa myös oikealla. Raitavalinnassa voit merkitä rumpuraidan [kuviovarastoa](29-kuviovarasto.md) varten.
- Napsauta MIDI-kuviota ja paina M tai **Mykistä**. Se vaikuttaa vain tähän sijoitukseen. Shift+napsautuksella voit merkitä useita. Ctrl+B avaa varaston.
- Osan kopiointi, siirtäminen, lisääminen ja poistaminen muokkaavat myös WAV-alueita ja automaatiota. WAV-lähteitä ei kirjoiteta uudelleen. Rajakohdissa käytetään tiedoston eri kohtiin viittaavia klippejä. Jos raja leikkaa häivytyksen tai jäljelle jäisi alle millisekunnin pala, muuta rajausta ennen siirtoa.
- Käyrät jaetaan rajalla interpoloituihin arvoihin. Myöhemmin käsin muokatun WAV-raidan tai käyrän päälle ei kirjoiteta kumottaessa. Kumoa tarvittaessa ensin erillisen editorin muutokset. Yksittäisen MIDI-kuvion siirto, vaihto tai mykistys ei siirrä WAV-ääntä eikä kappaleautomaatiota.

## Kokeile rumpufilliä

1. Aseta rumpujen kierroksi 16 riviä. Jätä bassolle 32 ja soinnuille 64. Kirjoita nuotteja jokaiselle raidalle.
2. Avaa Sovitus ja paina **Kopioi** (Ctrl+D). Uuden osan jokaisella raidalla on oma kopio MIDI-kuviosta.
3. Napsauta uuden osan rumpuraitaa ja paina **Pura loop**. Saat tähän osaan erillisen 64 rivin rumpukuvion. Aiemman neljän toiston nuotit ja kestot säilyvät. Muokkaa vaikkapa kolmannen kierroksen viimeisiä rivejä trackerissa.
4. Jos haluat jakaa nuotit osien välillä, valitse osanumeron oikeasta valikosta **Lisää linkitetty toisto**. Irrota vain rumpuraita Ctrl+Shift+D:llä, jos haluat muuttaa sen nuotteja erikseen.
5. Pidä Ctrl pohjassa ja vedä hiirellä kuviota saman raidan toiseen osaan linkittääksesi sen. Kohteen vanha kuvio säilyy Kuvio-valikossa. Ctrl+Z kumoaa linkityksen. Oikea painike kuviolla avaa raitakohtaisen valikon.

## Ohjaus

| Toiminto | Komento |
| --- | --- |
| Avaa tai sulje sovitus | Ctrl+G |
| Valitse raita tai osa | Nuolet |
| Avaa valittu kohta trackerissa tai WAV-editorissa | Kaksoisnapsautus tai Enter |
| Kopioi kuvio varastosta | Alt+vasen/oikea |
| Lisää tyhjä osa, kopioi tai poista | Ctrl+Insert, Ctrl+D, Ctrl+Delete |
| Siirrä koko osaa | Ctrl+Shift+Page Up / Page Down |
| Zoomaa, selaa aikaa tai selaa raitoja | Ctrl+rulla, Shift+rulla, rulla |
| Koko kappale, osa, kursorista, pysäytä | F5, F6, F7, F8 |

Aikajana näyttää myös viimeisen osan yli jatkuvat äänitteet. WAV-tiedoston voi pudottaa suoraan aikajanalle raidalle, jolla ei ole soitinta. Aika pyöristyy trackerin riville. Klipin siirto ja rajaus tapahtuvat F9-editorissa. Tempoa muutettaessa WAV pysyy absoluuttisessa ajassa. Klippien lisäykset eivät kuulu trackerin kumoamishistoriaan.

## Sarakkeet ja tiedostot

Uudella raidalla on yksi nuottisarake. Raidannimen vieressä oleva 1+ avaa valinnan 1–4. Saraketta, jossa on nuotteja tai katkaisuja jossakin raidan kuviossa, ei voi piilottaa. Lisäsävelet mahtuvat edelleen samaan soluun ja näkyvät pianorullassa. Vanhojen L1–L4-projektien käytössä olevat sarakkeet tulevat näkyviin. Tallenna uudella nimellä. L5-projekti tarvitsee Loimin 0.7.2 tai uudemman.

Ensimmäinen aikajana käyttää yhteisiä osarajoja. Eripituiset kierrot alkavat alusta osan vaihtuessa. Yksittäisiä MIDI-sijoituksia voi siirtää ja ryhmitellä.

## Sovituksen pikaohje ja transponointi

**?** osanumeron vieressä tai **F1** avaa ohjeen. Tee toinen osa painamalla **Kopioi**. Valitse toisesta osasta basso, lisää melodia Shift+napsautuksella ja jätä rummut valitsematta. Napsauta valittua kuviota oikealla ja valitse **Transponoi valinta**. Koko osan komento vaikuttaa myös MIDI-rumpuihin. WAV-äänet eivät muutu.

**Alt+Q/A** nostaa tai laskee yhden puolisävelaskeleen, Shift mukana oktaavin. **Alt+0** nollaa siirron. **Ctrl+Z** kumoaa. Nämä komennot koskevat sovitusnäkymää. Trackerin Alt+Q/A muuttaa itse nuotteja.

Sovitus näyttää siirron kuvion numeron vieressä. Siirto koskee vain kyseistä esiintymää. Alkuperäinen nuottidata ja muut toistot säilyvät. Rajat ovat ±48 puolisävelaskelta ja soiva MIDI-alue 0–127. Uusi linkitetty osa perii lähtöosan siirrot.

Tallenna transponoitu projekti uudella nimellä. Se käyttää L7-muotoa, jota vanha versio ei avaa. Nimet, värit, suosikit, yli 64 kuvion varastot ja paikalliset mykistykset vaativat L8-muodon myös transponoiduissa projekteissa.
