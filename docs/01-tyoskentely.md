# Työskentely

[Loimi](../README.md) · Käyttötavoitteet ovat suunnittelun lähtökohta. Tarkat näppäimet ovat kokeiltavia oletuksia.

## Soitin kuuluu raidalle

Raidan otsikossa näkyvät nimi, instrumentti, FX sekä mykistys ja soolo. Tyhjällä raidalla lukee **Lisää instrumentti**. Samalla toiminnolla voi vaihtaa soittimen. Erillinen ikkunakuvake avaa sen oman editorin. Myös oikean napin valikossa on molemmat toiminnot teksteinä.

Valitsin avautuu kentän viereen, haku aktiivisena. Ylimpänä ovat viimeksi käytetyt ja suosikit, sitten kaikki löydetyt soittimet. Enter lataa, Esc peruu. Raidan FX-kenttä näyttää efektit. Uudelleenskannaus ja epäonnistuneen latauksen syy löytyvät samasta valitsimesta.

- Kun soitin on latautunut, kohdistus palaa edelliseen nuottisoluun. Soittimen oma ikkuna aukeaa vain pyynnöstä.
- MIDI-koskettimisto soittaa valittua instrumenttiraitaa. Äänitys on erillinen näkyvä valinta. Raidan vaihto ei saa jättää edellistä soitinta soimaan vahingossa.
- Jos vaihto epäonnistuu, vanha soitin, nuotit ja automaatio jäävät talteen. Toiseen soittimeen sopimattomia automaatioita ei kytketä parametrin järjestysnumeron arvauksella.
- Jos ääntä ei kuulu, raidalta näkee MIDI-tulon, ulostulon tason ja mahdollisen mykistyksen. Äänilaitteen tila näkyy yläpalkissa.

## Tracker pelkällä näppäimistöllä

Nuottisolussa kirjoitus on aina käytössä. Valittu solu ja raidan otsikko ovat selvästi merkittyjä. Esikuuntelu ilman kirjoitusta on erikseen valittava näkyvä tila. Toiston käynnistys ei kytke live-äänitystä eikä siirrä kirjoituskursoria väkisin.

| Toiminto | Ehdotettu oletus |
| --- | --- |
| Avaa valitun raidan soitinvalitsin | Ctrl+I |
| Syötä nuotti | Z X C V B N M valitun oktaavin valkoisille koskettimille |
| Tyhjennä solu tai valinta ja säilytä ajoitus | Piste tai Delete |
| Siirrä alempia tapahtumia ylöspäin | Oma nimetty komento, ei oletuksena Backspace |
| Katkaise ääni | Oma Note Off -komento |
| Kopioi, leikkaa, liitä, kumoa, tee uudelleen | Ctrl+C, X, V, Z, Y |
| Tallenna, avaa | Ctrl+S, Ctrl+O |
| Tracker, pianorulla, sovitus | F2, F3, F4 |
| Alusta, patternia toistaen, kursorista, pysäytä | F5, F6, F7, F8 |
| Näytä tai piilota mikseri | F9 |

Piste tunnistetaan myös suomalaisella näppäimistöllä. Numeronäppäimistön desimaalierotin määritellään erikseen. Nuotin poisto poistaa sen keston ja nuottikohtaiset tiedot. Raidan automaatio säilyy. Piste ei ole Note Off. Riviaskeleen valinta 0, 1, 2, 4 tai muu näkyy editorin yhteydessä.

Tekstikenttä ja aktiivinen VST-ikkuna saavat kirjoitusnäppäimet ensin. Painallus ei koskaan kirjoita sekä nimeä että nuotteja. Näppäimen vapautus lähetetään soittimelle, joka sai painalluksen, vaikka kohdistus muuttuisi. Näppäinasetukset voi hakea nimellä, vaihtaa, viedä ja palauttaa. Ristiriidasta ilmoitetaan ennen muutosta.

## Pianorulla pelkällä hiirellä

Oikea painallus nuottialueella avaa osoittimen viereen työkalupaletin. Ensimmäiset työkalut ovat valinta, kynä ja kumi. Valinta pysyy, kunnes sen vaihtaa. Valikon on mahduttava myös näytön reunaan. Nuotin päällä samassa valikossa on kopiointi, jako, mykistys ja ominaisuudet.

- Kynällä vedetään nuotin kesto. Valintatyökalulla siirretään nuottia tai rajataan joukko. Reunasta venytetään. Lyhyillä nuoteilla suurennus ja erillinen ominaisuuskenttä auttavat.
- Velocity näkyy omana alakaistanaan. Ruudukko, kvantisointi, esikuuntelu, zoomaus, toisto, kumoa ja tee uudelleen toimivat näkyvistä painikkeista.
- Keskipainikkeella voi liikuttaa näkymää. Vierityspalkit toimivat myös kahden painikkeen hiirellä.
- F2 ja F3 vaihtavat saman patternin näkymää. Aika, valitut nuotit ja toistokohta säilyvät. Kumpikin editori muistaa oman zoomauksensa.

## Hyväksymiskoe

Lataa SID-X näppäimistöllä, kirjoita kuvio, poista yksi nuotti pisteellä ja kumoa. Siirry pianorullaan. Laske näppäimistö pois, tee kopio kuviosta, muuta kahden nuotin kestoa, kuuntele ja tallenna hiirellä. Kirjaa jokainen kohta, jossa toiminto piti etsiä asetuksista.
