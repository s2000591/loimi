# Tekninen rakenne

[Loimi](../README.md) · Ensisijainen kokeilu on Windows x64, C++, CMake, JUCE ja Tracktion Engine. Versiot ja toteutuksen sopivuus vahvistetaan koekäännöksellä.

## Vastuunjako

[Tracktion Engine](https://www.tracktion.com/develop/tracktion-engine) tarjoaa Edit-mallin, tiedosto- ja MIDI-toiston, pluginien käytön, automaation ja renderöinnin lähtökohdat. [Moottorin omat esimerkit](https://github.com/Tracktion/tracktion_engine/tree/develop/examples) ovat ensimmäinen tarkistuspiste. Tarkista moottorin mukana tuleva JUCE-versio ennen erillisen JUCE-riippuvuuden lisäämistä.

| Osa | Vastuu |
| --- | --- |
| Loimin käyttöliittymä | Näppäimet, hiiri, valinnat, ikkunat ja piirtäminen |
| Loimin kappalemalli | Muokattavat nuotit, patternien identiteetti, sijoitukset, viritys ja komentohistoria |
| Moottorisovitin | Muuntaa muutokset toistoon, kytkee soittimet, kerää niiden tilan ja välittää toistokohdan |
| Tracktion Engine ja JUCE | Testattavat palvelut ovat aikajana, toisto, laitteet, VST3, äänitys, miksaus ja tiedostovienti |

Tavoite on yksi kirjoitettava nuottiaineisto. Tee ensin tavallisista sijoituksista moottorin MIDI-klippejä. Jos reaaliaikainen vaihto katkoo muita raitoja, kokeile vain live-tapahtumille erillistä ajastusta saman moottorin sisällä. Älä lähetä samaa nuottia sekä klipistä että live-lähteestä. Projekti pitää voida avata ilman edellisen ajon toistovälimuistia.

## Mikseri

Ensimmäinen versio käyttää kiinteää signaalitietä. Käyttäjä ei tarvitse reititysnäkymää.

| Kohta | Signaalin kulku |
| --- | --- |
| Instrumenttiraita | MIDI → yksi soitin → peräkkäiset insert-efektit → panorointi ja taso → master |
| Audioraita myöhemmin | Äänite tai monitoroitava tulo → sama efektiketju ja säädöt → master |
| Master | Raitojen summa → master-efektit → master-taso → stereoäänilaite tai WAV |

Raitakohtaiset mykistys, soolo ja stereomittari. Useampi soolo voi olla päällä. Mykistys voittaa saman raidan soolon. Mittarit näyttävät lähtötason säädön jälkeen ja yliohjaus jää näkyviin kuittaukseen. Alkuun VST3:n päästereolähtö. Monilähdöt, apulähdöt, alaryhmät, sivuketjut ja vapaasti kytkettävä audioreititys vaativat erillisen käyttötarpeen.

Mikserin ja raidan otsikon säädöt muuttavat samaa arvoa. Automaatio kohdistetaan raidan, instanssin ja parametrin tunnisteella. Ensimmäinen työnkulku on nupin liikuttaminen ja **Automatisoi viimeksi muutettu**. Älä tallenna jokaista liikettä automaatioksi ilman kirjoitustilaa.

## Toisto ja virhetilanteet

- Skannaa VST3:t erillisessä apuprosessissa, tallenna tulokset ja merkitse kaatunut ehdokas ohitettavaksi. Mahdollista yksittäinen uusintayritys. Tämä suojaa skannausta. Toiston aikainen pluginien prosessieristys on erillinen myöhempi päätös.
- Valmistele lataukset ja reilusti muistia vaativat muutokset poissa äänikutsusta. Välitä valmiit muutokset lohkorajalla. Ei levyhakua, käyttöliittymäkutsuja, odottavia lukkoja tai muistivarauksia Loimin omassa reaaliaikapolussa.
- Ajoita MIDI lohkon sisäiseen näytekohtaan. Käytä puoliavointa aikaväliä, jotta rajalle osuva tapahtuma tulee täsmälleen kerran. Tarkista tempo, siirtyminen keskelle nuottia, looppi, pysäytys ja viivekompensaatio.
- Jos plugin puuttuu, avaa muu projekti. Puuttuva soitin on hiljainen, puuttuva efekti ohitetaan näkyvällä varoituksella. Säilytä alkuperäinen tilalohko myös seuraavaan tallennukseen.
- Jos ASIO-laite katoaa, pysäytä turvallisesti ja tarjoa laitteen valinta. Testaa kehityksessä myös Windowsin oma äänilaite. Tarkista ASIO-toteutuksen ja valitun SDK:n ehdot erikseen.
- WAV-vienti käyttää samaa sovitusta, automaatiota, mikseriä ja tempokarttaa. Alkuun stereo, 32-bittinen liukuluku, projektin näytteenottotaajuus, ei normalisointia. Määrittele loppuhännän pituus. Testaa vienti tunnetulla deterministisellä lähteellä ja viiveellisellä efektillä.

## Ensimmäinen tekninen päätös

Aja [vaiheen 0 koe](06-vaiheet.md) ennen laajaa editorityötä. Kirjaa moottorin ja JUCE:n commitit, kääntäjä, rakennuskomennot, ääniasetukset sekä tulos. Jos ongelma koskee vain yhtä ominaisuutta, rajaa sovitin sen ympärille. Arvioi koko moottorivalinta uudelleen vasta toistettavan esteen perusteella.

## EQ ja kanavakaista myöhemmin

Ensimmäisissä kokeiluversioissa ei ole sisäistä EQ:ta, kompressoria, porttia eikä joka raidalle automaattisesti ladattavaa kanavakaistaa. Kun insertit toimivat, kokeile tavallista EQ-pluginia tarpeen mukaan. Tyhjä raita pysyy tyhjänä.

Jos saman EQ:n etsiminen toistuu, kokeile ensin suosikkia tai pikavalintaa. Pikavalinta avaa aiemmin valitun instanssin tai lisää ensimmäisellä käyttökerralla yhden näkyvän insertin. Ohitus, järjestys, automaatio ja tallennus toimivat kuten muillakin efekteillä. Jos ongelma onkin monen raidan säätöjen vertailu, kokeile myöhemmin valitun raidan avattavaa säätöpaneelia. Päätä sisäisestä EQ:sta vasta näiden kokemusten pohjalta.
