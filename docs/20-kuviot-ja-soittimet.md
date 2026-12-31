# Loimi 0.7.3 · Kuviot ja soittimet

## Kaksi soitinta samassa sarakkeessa

1. Lataa vaikkapa Muuntaja raidalle 01 ja SID-X raidalle 02. Jätä toisen raidan nuotit tyhjiksi. Soittimen nimi avaa sen ikkunan. Oikealla painikkeella voit vaihtaa soittimen.
2. Kirjoita ensimmäiselle raidalle muutama nuotti. Napsauta yhden nuotin INS-numeroa tai paina Alt+I ja valitse SID-X. Alt+ylös ja Alt+alas selaavat ladattuja soittimia. Nuotin oikea painike avaa saman valikon.
3. Soita F6:lla. Oletusarvo seuraa raidan omaa soitinta. Keltainen numero on nuotille annettu kohderaita. ** tarkoittaa useita kohteita samassa solussa. Valikosta voi vaihtaa koko soinnun tai erikseen yhden sävelen. Aluevalinta vaihtaa kaikki valinnan nuotit.
4. Muuntajan ja SID-X:n voimakkuus, efektit, automaatio ja mykistys ovat kohdesoittimien mikserikanavilla. Lähettävä raita säilyttää nuottien ajoituksen ja katkaisut. Sama nuotti ei soi kahdesti. Jos vaihdat kohderaidalle uuden VST3:n, viittaukset soittavat sitä.
5. Jos poistat kohderaidan, !! merkitsee hiljaista nuottia. Valitse uusi kohde INS-valikosta. Myös projektista toiseen leikepöydällä siirretyt nimenomaiset viittaukset vaativat uuden valinnan.

Uusiin nuotteihin käytetään oletuksena oman raidan soitinta. Olemassa olevan nuotin sävelkorkeutta vaihtaessa kohde säilyy. Koskettimiston suora monitorointi käyttää valittua raitaa.

## Vaakasuora sovitus

- Ctrl+G avaa sovituksen. **Kopioi** tai Ctrl+D lisää nykyisen osan perään itsenäisen kopion MIDI-kuvioista. Valitun aikavälin WAV-klipit ja kappaleautomaatio kopioituvat mukana. Vanhojen projektien linkit säilyvät.
- Valitse osavalikosta **Lisää linkitetty toisto**, jos haluat muokata toistojen nuotteja yhdessä. Kuvion ×-merkki kertoo, monessako osassa se on käytössä.
- Alt+vasen/oikea selaa varastoa. Valinta tuo oman kopion. Peräkkäinen selaaminen samalla raidalla käyttää yhtä uutta paikkaa, kunnes muokkaat kopiota. Varastoon mahtuu 64 kuviota raitaa kohti.
- Vedä MIDI-kuviota vaakasuunnassa tai käytä Shift+vasen/oikea yhden rivin askelin. Alku @ on kiinnitetty kappaleen riville, joten kuvio voi ylittää osarajan. F5 soittaa loppuun. F6 kierrättää valittua osaväliä. F7 aloittaa kursorista.
- Napsauta ensimmäistä kuviota ja lisää muita Shift+napsautuksella. G ryhmittää valitut myös eri osista. Siirrä jostakin jäsenestä. Shift+G purkaa ryhmän ja säilyttää sijainnit. Ryhmittely kiinnittää jäsenten aloitukset nykyisille riveille.
- Ryhmä avaa myös sijoituksen pituudet ja palautuksen osan alkuun. Pituus rajaa vain tämän esiintymän. Kierto muuttaa linkitetyn lähdekuvion jaksoa. Pura loop avaa lyhyet kierrot erikseen muokattaviksi.
- Ctrl+veto linkittää lähdekuvion saman raidan toiseen osaan. Kohde pitää oman paikkansa. Irrota tekee itsenäisen kopion. Alt+napsautus avaa päällekkäisten kuvioiden valinnan. Ctrl+Z ja Ctrl+Y kumoavat ja palauttavat.
- Ctrl+rulla zoomaa, Shift+rulla selaa aikaa ja rulla selaa raitoja. Kaksoisnapsautus avaa lähteen. Enter avaa valitun kuvion.
- Jokaisella osalla on yksi sijoitus raitaa kohden. Voit siirtää sen vapaasti riville 0–8191 ja lyhentää sitä. Uuden sijoituksen saat lisäämällä osan. Ryhmä sitoo MIDI-sijoitusten liikkeen, ei WAV-klippejä eikä automaatiota. WAV-äänet pysyvät sekunneissa.

Vanhoja L1–L5-tiedostoja voi avata. Tallenna kokeilu eri nimellä, sillä uusi L6-projekti edellyttää versiota 0.7.3 tai uudempaa.
