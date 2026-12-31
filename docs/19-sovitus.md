# Vaakasuuntainen sovitus · 0.7.2

Uudemman version veto- ja ryhmittelykomennot ovat [0.7.3-ohjeessa](20-kuviot-ja-soittimet.md).

Aloita suoraan trackerissa. Kirjoita kaikkien raitojen nuotit samaan 64 rivin osaan. Voit jatkaa näin koko kappaleen ajan. Paina **Sovitus** tai **Ctrl+G** nähdäksesi samat nuotit ja WAV-raidat aikajanalla. Yläreunan numerot ovat kappaleen osia, niiden alla ovat rivinumerot. Jokainen vaakaraita näyttää omien kuvioidensa numerot, toistot ja nuotit.

## Kokeile rumpufilliä

1. Aseta rumpujen kierroksi 16 riviä. Jätä bassolle 32 ja soinnuille 64. Kirjoita nuotteja jokaiselle raidalle.
2. Avaa Sovitus ja paina Toista (Ctrl+D). Uusi osa käyttää edellisen osan kuvioita.
3. Napsauta uuden osan rumpuraitaa ja paina **Avaa kierrot**. Saat tähän osaan erillisen 64 rivin rumpukuvion. Aiemman neljän toiston nuotit ja kestot säilyvät. Muokkaa vaikkapa kolmannen kierroksen viimeisiä rivejä trackerissa. Basso ja soinnut pysyvät linkitettyinä.
4. Jos haluat säilyttää 16 rivin kierron ja muuttaa kaikkia neljää toistoa kerralla, käytä **Irrota** (Ctrl+Shift+D). Osan numeron oikeasta painikkeesta voit irrottaa myös kaikki osan kuviot samalla kertaa.
5. Vedä hiirellä kuviota saman raidan toiseen osaan linkittääksesi sen. Kohteen vanha kuvio säilyy Kuvio-valikossa. Ctrl+Z kumoaa linkityksen. Oikea painike kuviolla avaa raitakohtaisen valikon.

## Ohjaus

| Toiminto | Komento |
| --- | --- |
| Avaa tai sulje sovitus | Ctrl+G |
| Valitse raita tai osa | Nuolet |
| Avaa valittu kohta trackerissa tai WAV-editorissa | Kaksoisnapsautus tai Enter |
| Vaihda valitun raidan kuvio | Alt+vasen/oikea |
| Lisää osa, toista tai poista | Ctrl+Insert, Ctrl+D, Ctrl+Delete |
| Siirrä koko osaa | Ctrl+Shift+Page Up / Page Down |
| Zoomaa, selaa aikaa tai selaa raitoja | Ctrl+rulla, Shift+rulla, rulla |
| Koko kappale, osa, kursorista, pysäytä | F5, F6, F7, F8 |

Aikajana näyttää myös viimeisen osan yli jatkuvat äänitteet. WAV-tiedoston voi pudottaa suoraan aikajanalle raidalle, jolla ei ole soitinta. Aika pyöristyy trackerin riville. Klipin siirto ja rajaus tapahtuvat F9-editorissa. WAV pysyy absoluuttisessa ajassa, kun siirrät tai toistat osia. Klippien lisäykset eivät kuulu trackerin kumoamishistoriaan.

## Sarakkeet ja tiedostot

Uudella raidalla on yksi nuottisarake. Raidannimen vieressä oleva 1+ avaa valinnan 1–4. Saraketta, jossa on nuotteja tai katkaisuja jossakin raidan kuviossa, ei voi piilottaa. Lisäsävelet mahtuvat edelleen samaan soluun ja näkyvät pianorullassa. Vanhojen L1–L4-projektien käytössä olevat sarakkeet tulevat näkyviin. Tallenna uudella nimellä. L5-projekti tarvitsee Loimin 0.7.2 tai uudemman.

Ensimmäinen aikajana käyttää yhteisiä osarajoja. Eripituiset kierrot alkavat alusta osan vaihtuessa. MIDI-kuvioiden vapaa sijoittelu keskelle osaa ja valittujen raitojen ryhmittely omiksi moniraitaisiksi klippeikseen jäävät jatkokehitykseen.

## Sovituksen pikaohje ja transponointi

**?** osanumeron vieressä tai **F1** avaa ohjeen. Tee toinen osa painamalla **+ Linkki**. Valitse toisesta osasta basso, lisää melodia Shift+napsautuksella ja jätä rummut valitsematta. Napsauta valittua kuviota oikealla ja valitse **Transponoi valinta**. Koko osan komento vaikuttaa myös MIDI-rumpuihin. WAV-äänet eivät muutu.

**Alt+Q/A** nostaa tai laskee yhden puolisävelaskeleen, Shift mukana oktaavin. **Alt+0** nollaa siirron. **Ctrl+Z** kumoaa. Nämä komennot koskevat sovitusnäkymää. Trackerin Alt+Q/A muuttaa itse nuotteja.

Sovitus näyttää siirron kuvion numeron vieressä. Siirto koskee vain kyseistä esiintymää. Alkuperäinen nuottidata ja muut toistot säilyvät. Rajat ovat ±48 puolisävelaskelta ja soiva MIDI-alue 0–127. Uusi linkitetty osa perii lähtöosan siirrot.

Tallenna transponoitu projekti uudella nimellä. Se käyttää L7-muotoa, jota vanha versio ei avaa. Jos kaikki siirrot ovat nollassa, tallennus käyttää edelleen L6-muotoa.
