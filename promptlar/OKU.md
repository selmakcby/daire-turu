# Prompt'lar: kat planından daire filmi

Bu prompt'lar Claude sohbetine sırayla yapıştırılır. Claude'a Higgsfield bağlı olmalı (Adım 1). Köşeli parantez içindeki yerleri kendi dairene göre değiştir. Önce ucuz taslak, sonra final: her ücretli adımdan önce fiyatı sor.

## Adım 1 — Bağla
Prompt yok. higgsfield.ai/mcp → Claude sekmesi → "Add Higgsfield to Claude" → bağlayıcıyı onayla.

## Adım 2 — Maketi çizdir

```
Use Higgsfield. In the Higgsfield sandbox, clone https://github.com/selmakcby/daire-turu (if the folder already exists, delete it and clone again) and run ./kur-ve-ciz.sh. It takes about two minutes, so run it in the background and check on it. It builds a small C++ renderer and draws the apartment described in plan.json as a white 3D model video: an orbit above the apartment with the roof removed, then an eye-level walk through it.

When it finishes, show me the contact sheet (cikti/foy.jpg) and tell me the length, the frame count and the walk report the program prints. Do not generate anything paid yet.
```

Kendi dairen için (isteğe bağlı, Adım 2'den önce):

```
Here is my floor plan: [kat planı görseli ya da oda oda ölçüler, metre]. Read README.md in the repo and write a new plan.json for this apartment in the same format: rooms, walls, door openings, windows, simple furniture, and the two camera shots. Use real sizes in metres. Then run ./kur-ve-ciz.sh with it and show me the contact sheet.
```

## Adım 3 — Seedance 2.6 ile taslak (ucuz)

```
Upload the white model video to Higgsfield and use Seedance 2.6 Flash (the cheaper model, not Seedance 2.6), video edit mode with the model video as the video reference, 720p, with sound, to turn it into a photoreal furnished apartment, like a premium real estate listing film. Show me the price first.

Keep the camera move, the timing, the cut, and every wall, door opening, window and piece of furniture exactly where it is. Do not add or remove walls.

SHOT 1 (0-8 s, orbit above the apartment with the roof removed): a photoreal cutaway of a furnished apartment seen from above, like a detailed architectural scale model photographed in a bright studio. [Warm oak floors, white plaster walls, a beige linen sofa, an oak dining table with four chairs, a white kitchen with a stone-top island, beds with soft linen bedding, a tiled bathroom, a balcony with a wooden deck and a slim metal railing.] Soft even daylight, clean light neutral background.

SHOT 2 (8-20 s, eye-level walk from the entrance hall through the living room, past the kitchen island, toward the balcony): the same apartment as a real, bright, lived-in interior. [Warm oak floor, white walls and ceiling, the beige linen sofa with cushions and a throw, a wool rug, a low oak TV unit with a switched-off television, the oak dining table and chairs, the white kitchen with a stone countertop island and two pendant lights, a tall steel fridge, glass windows with thin frames and a generic city view in soft morning light, sheer curtains, green plants, plain walls.]

Remove every flat grey colour. No people. No artwork, no text, no signs, no logos, no brands. Sound: soft quiet room ambience only, no music, no voices.

When it is done, put my white model and the result side by side and show me one frame for every second.
```

## Adım 4 — Bir şeyi düzelt

Örnek: ilk taslakta sondaki balkon kapısı pencereye dönmüş, giriş holü karanlık çıkmıştı.

```
Two things are wrong. The entrance hall is too dark: make it bright, with white walls and a warm ceiling light. And the large opening the camera walks toward at the end is NOT a window: it is a floor-to-ceiling open glass balcony door with no wall below it, and through it you see the wooden balcony deck, the slim metal railing and the city beyond. Keep everything else. Make the cheap draft again and show me the old and the new ending side by side.
```

Maketin kendisinde bir şey değişecekse (ör. koltuğun yeri): prompt'la değil `plan.json`'da.

```
In plan.json, move the sofa 30 cm away from the TV, toward the entrance, run ./kur-ve-ciz.sh again and show me the new contact sheet.
```

## Adım 5 — Final

```
I approve this draft. Now make the final with Seedance 2.6 (not Flash), video edit mode, 720p, with the same model video and the same prompt. Show me the price first. Then show me the final next to the white model.
```

Not: 1080p istersen prompt'ta 720p yerine 1080p yaz ve fiyatı yeniden sor; daha pahalıdır. Final içerik filtresine takılırsa (bende ilk denemede oldu, kredi kesilmedi) prompt'tan duvar tablolarını ve açık televizyon görüntüsünü çıkar.

## İsteğe bağlı — kendi manzaran

```
Here is a photo of the real view from this apartment: [balkondan çekilmiş fotoğraf]. Upload it to Higgsfield and make the draft again with this photo as an image reference. Through the windows and from the balcony in SHOT 2 show the view from this photo. Keep everything else the same.
```

## İsteğe bağlı — aynı daire, başka döşeme

```
Make one more cheap draft of the same model video with a different interior: [dark walnut floor, charcoal sofa, black kitchen with brass details, evening light with warm lamps]. Keep every wall, the furniture positions and the camera exactly the same. Show me both versions side by side.
```
