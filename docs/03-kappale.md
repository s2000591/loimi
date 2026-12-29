# Kappale ja toisto

[Loimi](../README.md) · Ehdotus projektimalliksi. Ensimmäinen toteutus käyttää tästä vain osaa.

## Yksi nuotti, kaksi editoria

| Käsite | Omistaa |
| --- | --- |
| Kappale | Tempokartta, tahtilajit, raidat, patternit, sovitus ja viritykset |
| Raita | Pysyvä tunniste, nimi, soitin tai audiotulo, peräkkäiset efektit ja mikseriasetukset |
| Patterni | Paikallinen pituus, rivijako, nuotit, ohjaustapahtumat ja lisäsarakkeet |
| Sijoitus | Raidan ja patternin tunnisteet, alku, näkyvä kesto, aloituskohta ja transponointi |
| Nuotti | Tunniste, alku, kesto, sävel, voimakkuus ja nuottikohtaiset tiedot |
| Audioklippi | Lähdetiedosto, alkuperäinen näytteenottotaajuus, lähteen alku ja pituus näytteinä sekä sijoitus |

Soitin kuuluu raidalle. Patternin vaihtaminen ei luo uutta soitininstanssia. Linkitetty kopio viittaa samaan patterniin. **Tee itsenäiseksi** kopioi sisällön ja antaa uuden tunnisteen. Linkki näkyy sijoituksessa ennen ensimmäistä muutosta.

Tallenna nuotin alku ja kesto musiikkiajassa, esimerkiksi kokonaislukumurtolukuna neljäsosasta. Muunna ääninäytteiksi tempokartan avulla absoluuttisesta ajasta. Älä pyöristä kokonaisen patternin kestoa jokaisella kierroksella uudelleen. Kenttäarvojen esitystapa ja ruudukko eivät muuta ajoitusta.

Koe neljällä rivillä neljäsosaa kohti, kun yksi neljäsosa on 960 esimerkkipulssia. Pianorullassa nuotti alkaa kohdasta 257 ja kestää 513. Tracker näyttää rivin 1 ja viiveen +17. Kun nuottia siirretään yksi rivi, uusi alku on 497 ja kesto yhä 513. Pelkkä näkymän vaihto tai rivijaon muutos ei saa kvantisoida. Päällekkäiset nuotit saavat rinnakkaiset sarakkeet. Note Off muuttaa kohdennetun nuotin loppua.

## Sovitus ja itsenäinen toisto

Käyttökoe alkaa yhdellä pyörivällä SID-X-kuviolla. Lisää Pumin rummut ja Muuntajan soinnut niin, että kuvio jatkaa keskeytyksettä. Sovitus on valinnainen. Tyhjässä kappaleessa voi soittaa yhden patternin rakentamatta aikajanaa.

| Raita | Pituus riveinä | Tapahtuma yhteisellä rivillä 32 |
| --- | --- | --- |
| Pum | 16 | A vaihtuu B:hen, B alkaa riviltä 0 |
| SID-X | 48 | Jatkuu paikalliselta riviltä 32 |
| Muuntaja | 128 | Rivi 32, pitkä sointu jatkuu |

Esimerkissä kaikilla on sama rivijako, tahtilaji 4/4 ja neljä riviä neljäsosassa. Tilaa vaihto rivillä 27 seuraavaan tahtiin. Näytä odottava valinta ja sen toteutumishetki. Uusi valinta korvaa edellisen odottavan valinnan, Esc peruu sen. Myöhemmin ajoitusvaihtoehtoina heti, isku, tahti ja paikallisen kierroksen loppu.

Vaihdossa lopetetaan vain vaihtuvan kuvion omistamat aktiiviset nuotit. Käsittele nuottien loput ennen uusia alkuja samalla hetkellä. Vanha ajastettu lopetus ei saa sammuttaa uuden kuvion samaa säveltä. Älä nollaa masteria, efektihäntiä tai muiden raitojen vaihetta. Pysäytys vapauttaa nuotit ja pedaalit. Erillinen paniikkikomento katkaisee jumittuneen äänen.

Myöhemmin live-vaihdot voi tallentaa sovituksen sijoituksiksi. Tallenna toteutuneet vaihtohetket. Sovitukseen palaaminen on oma näkyvä komento, jotta samalla raidalla ei soi kaksi vahingossa päällekkäistä lähdettä.

## Mikrotonaalisuus

Ensimmäisessä versiossa käytetään tavallista 12-TET-viritystä, A4 = 440 Hz. Sävelen tietomalli säilyttää asteikon askeleen, jakson, viritysviitteen ja hienosäädön. Tavallisen MIDI-numeron ja taajuuden laskenta tapahtuu ulostulossa. Säilytä myös tuodun virityksen sisältö projektissa.

Myöhemmin kokeillaan ensin 19-EDOa ja neljäsosasäveliä, sitten puhdasvireisiä suhteita, Scala-asteikkoja ja näppäinkarttoja. Jakson suhdetta ei lukita arvoon 2. Tracker ja pianorulla käyttävät samaa asteikkoa.

Valitse välitystapa soittimen kykyjen mukaan. Testaa erikseen suora taajuusohjaus, MPE ja soittimen oma viritystuki. Tavallinen yhteinen pitch bend muuttaa koko kanavaa. Jos kahdelle nuotille ei voi antaa eri poikkeamia, näytä rajoite ennen soittoa ja anna käyttäjän valita mahdollinen pyöristys. Alkuperäinen sävel säilyy.

## Tallennus

Versioitu projektitiedosto, alustava pääte `.loimi`. Säilytä soittimen ja efektien tunnisteet, valmistaja, tila, automaation pysyvät parametritunnisteet sekä puuttuvien laajennusten tuntemattomat kentät. Äänitteet tallennetaan projektin viereiseen Audio-hakemistoon suhteellisin poluin. Puuttuva tiedosto voidaan paikantaa uudelleen.

Kirjoita ensin väliaikainen tiedosto, tarkista luettavuus ja korvaa vasta sitten vanha. Pidä palautuskopio. Älä ylikirjoita tuntemattoman uudemman formaatin projektia. Kumoaminen käsittelee yhden hiirivedon tai liittämisen yhtenä muutoksena. Ikkuna-asettelu tallennetaan työpisteelle erikseen.
