# Loimi 0.5.0 · Automaatio

## Kokeile Muuntajalla

1. Avaa Muuntaja trackerissa ja valitse 16 rivin osa. Paina Alt+4 ja kirjoita B Q E Q. Aloita kierto F6:lla.
2. Avaa **F4 Auto**. Valitse vasemman yläkulman valikosta Muuntaja ja Hehku. Voit myös avata soitinikkunan, kääntää Hehkua ja painaa **Viimeisin**, jos soitin ilmoittaa säätöeleen isännälle.
3. Napsauta käyrään kolme pistettä. Kokeile riville 0 noin 10 %, riville 8 noin 85 % ja riville 16 taas 10 %. Viimeinen piste on kierron loppurajalla. Samat alku- ja loppuarvot tekevät kierrosta tasaisen.
4. Siirrä keskimmäistä pistettä ja vertaa tulosta **Ohita**-painikkeella. Muutos kuuluu hiiren vapauttamisen jälkeen.
5. Palaa F2:lla ja kopioi osa käyrineen Ctrl+D:llä. Paina F4 ja vaihda osa-painikkeesta koko kappaleeseen. Piirrä jälkimmäiselle puoliskolle eri kaari. F5 soittaa molemmat osat samoilla nuoteilla.
6. Tallenna kokeilu eri nimellä Ctrl+Shift+S. Avaa projekti uudelleen ja vertaa toistoa WAV-vientiin.

## Työkalut

| Toiminto | Käyttö |
| --- | --- |
| F2 / F3 / F4 | Tracker / pianorulla / automaatio. Toinen F4 palaa trackeriin. |
| Parametrin nimi | Valitse raidan soitin, efekti, voimakkuus, panorointi tai masterin säädin. Piste parametrin nimen edessä tarkoittaa tallennettua käyrää. |
| Viimeisin | Valitse viimeksi kosketettu VST3-parametri avoimista soitin- ja efekti-ikkunoista. Jos plugini ei ilmoita elettä, käytä luetteloa. |
| Napsautus tai veto tyhjään kohtaan | Lisää piste. Samassa ajankohdassa voi olla vain yksi piste. |
| Pisteen veto | Siirrä aikaa ja arvoa. Pisteet yhdistyvät suorilla viivoilla. |
| Oikea painike tai Delete | Poista osoitettu tai valittu piste. |
| Ruudukko | 1/4 on neljä trackeririviä, 1/16 yksi rivi ja 1/64 neljäsosa rivistä. Vapaa tai Shift vetämisen aikana antaa yhden pulssin tarkkuuden. |
| Osa / Koko kappale | Vaihda tarkastelualuetta. Aika on riveinä näkyvän alueen alusta. |
| Nuolet tai Page Up / Down | Vaihda osaa. F6 kierrättää valittua osaa. |
| Ohita | Kytke parametrin koko käyrä tilapäisesti pois ja takaisin. |
| Tyhjennä | Poista parametrin koko käyrä. Toiminto pyytää vahvistuksen myös osanäkymässä. |
| Ctrl+Z / Ctrl+Y | Kumoa tai palauta muutos valitun parametrin tämän muokkauskerran aikana. Yksi veto on yksi muutos. |

## Ajoitus ja rajat

Automaatio käyttää kappaleen aikajanaa. Pisteiden paikat säilyvät musiikkiajassa, kun tempoa muutetaan. Käyrä alkaa ensimmäisen pisteen arvosta ja jatkuu viimeisen pisteen arvolla. Käyrä ei nollaudu kuvion alussa. Kahden peräkkäisen osan rajapiste on yhteinen.

Osien järjestäminen, lisääminen tai poistaminen ei siirrä käyrää. Kappaleen lyhentäminen voi jättää pisteitä näkyvän alueen ulkopuolelle. Ohita ja Tyhjennä koskevat myös niitä. Efektin siirto ketjussa säilyttää sen automaation. Efektin poisto tai soittimen korvaaminen poistaa kyseisen instanssin automaation.

Pystyakseli näyttää säätimen liikeradan prosentteina. Esimerkiksi panoroinnin keskikohta on 50 %. Valitun pisteen kohdalla näkyy myös parametrin ilmoittama arvo. VST3-parametrien valikoima riippuu soittimesta. Jos tallennetun käyrän VST3-tunniste poikkeaa saman paikan nykyisestä tunnisteesta, Loimi keskeyttää avaamisen. Säilytä projektin alkuperäinen kopio.

Viimeisin valitsee muokattavan säätimen. Nupin liikkeen reaaliaikainen nauhoitus, kuviokohtaiset käyrät ja pisteiden välisen kaarevuuden säätö jäävät myöhemmiksi kokeiluiksi. Kuviokäyrien ideat: [Kuvioautomaatio](24-kuvioautomaatio.md).
