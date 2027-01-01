# Sanasto

[Loimi](../README.md) · Kehittäjän ohje 30.12.2026.

**Näitä termejä on käytettävä** kaikessa uudessa tekstissä: käyttöliittymässä, ohjeissa, muistioissa, tehtävänannoissa ja kehittäjälle kirjoitettaessa. Ohje koskee kaikkia Loimin tekijöitä, myös Claudea ja GPT:tä. Jos tarvittavaa termiä ei ole, lisää se ensin tähän.

| Termi | Merkitys | Älä käytä | Koodissa nyt |
| --- | --- | --- | --- |
| **Raita** | Yhden kotisoittimen paikka trackerissa ja sovituksessa | kanava | indeksi `t`, `tracks` |
| **Sarake** | Nuottipaikka raidan sisällä, 1–4 raitaa kohti | kanava, kaista | `Lane`, `voices`, `columns` |
| **Kuvio** | Yhden raidan nuotit, kaikki sarakkeet mukana | patterni | `Phrase` |
| **Osa** | Kaikkien raitojen kuviot samalta kohdalta, esimerkiksi väliosa | patterni | `Part`, `order` |
| **Kierto** | Kuvion oma toistopituus osan sisällä | loop | `Phrase::loop` |
| **Varasto** | Kuviot, joista otetaan kopio | pankki | `bank` on lähin vastine, mutta siihen viitataan |
| **Sijoitus** | Kuvion esiintymä tietyssä osassa ja tietyllä raidalla | | `Placement` |
| **Tahtilaji** | Osan tahdin jako iskuihin. Vaikuttaa vain näyttöön | rytmi | `Part::meter`, `Meter` |
| **Isku** | Tahdin osa, pituus riveinä | tahtiosa | `Meter::groups` |
| **Jakso** | Suunniteltu nimetty osaväli | | Myöhempi kokeilu |
| **Kanava** | Vain mikserin kanava. MIDI-kanavasta sanotaan aina MIDI-kanava. | | `Mixer.h` |

Clauden lisäykset, joita [raitamuistio](26-raidat-ja-osat.md) tarvitsee:

| Termi | Merkitys |
| --- | --- |
| **Kotisoitin** | Soitin, jota raidan uudet nuotit soittavat oletuksena |
| **Vieras** | Nuotti tai sarake, joka soittaa muuta kuin raitansa kotisoitinta |

## Siirtymä

Clauden tarkennus: vanhoja dokumentteja ja koodin nimiä ei muuteta erikseen. Korjaa vanha termi, kun muokkaat kyseistä kohtaa muutenkin. Koodin `Pattern` on muokattavan osan työkopio, ei kuvio.

Käyttöliittymässä sana patterni näkyy vielä toistovalikossa, toiston tilarivillä, uuden projektin nimessä ja näppäinohjeessa (`TrackerView.h`). Uuden projektin "Uusi patterni" voisi olla "Uusi kappale".
