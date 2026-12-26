# Compás En Vivo · 1.5 RC1

The fastest audition is a 16-bar rehearsal with a singer's break and a return to the chorus. Open **Compas-1.5-Live.html** locally in desktop Chrome. Start at a comfortable level. The audio engine, Studio percussion and Kumbia bank are inside the file.

## Which controls are on the instrument?

**FM-1** supports the independent part and Energy cues, the 727 Sound page, animated pad attacks, 6/8 and 12/8 step entry, persistent compound-meter shows and undoing the last save. Synth parameters are session settings on the unit. The recorded kit is the default at startup.

**Browser** adds the performance strip, rehearsal files, Stage arrangements, Saludo, guarded one-pass recording and pedal controls. These run on the computer. The browser does not read the show on the physical FM-1.

**Updating firmware erases the saved show on the unit.** Record your expressive timing edits separately. See the [release notes](RELEASE-NOTES-1.5-rc1.md) for details.

## Play the CDMX rehearsal

1. While stopped choose **11 · CDMX SONIDERA ★** in Groove.
2. Expand **Rehearsal file & MIDI pedals**, choose **Open form** and select **CDMX.cpform**. Check for 16 bars and press **Replay**. Allow about 38 seconds at 101 BPM.
3. Hear the second Verso lead into the Coro. Press **Hold** during Coro to keep both bars going. Press **Next** for Puente. Hold **SALUDO** while you speak, then let go. It eases down the band and keeps a timekeeper in front. Your voice goes through your own mic.
4. To finish early, select **Final**. That takes manual control. Try **Lift** while Final is waiting. The destination stays queued. At the end, replay your form or choose **Free** to conduct.

| Bars | Call | Energy |
|---|---|---|
| 1–2 | Intro | Base |
| 3–6 | Verso twice, fill into Coro | Base |
| 7–8 | Coro | Lift |
| 9–10 | Puente | Base |
| 11–12 | Break, fill back to Coro | Thin |
| 13–14 | Coro | Lift |
| 15–16 | Final | Base |

## Para tocarlo en español

Pulsa **Español**. Con la banda parada, elige **11 · CDMX SONIDERA ★**. En **Archivo de ensayo y pedal MIDI**, pulsa **Abrir forma** y busca **CDMX.cpform**. Pulsa **Repetir forma**. En el coro, pulsa **Repite** para darle otra vuelta. Cuando quieras pasar al puente, pulsa **Sigue**. Mantén pulsado **SALUDO** para mandar una dedicatoria y suéltalo para que vuelva la banda.

Para armar tu propia versión, detén la banda, elige la entrada y pulsa **Ensayar**. Marca las partes y pide el final. Pulsa **Guardar forma** y guarda también el repertorio por separado.

## Try the percussion

With the form stopped, press **Free**. Enable **Conga** in **Layers** to add the part. **Conga** in **Synth** changes the sound of that family. Compare muted, open and low strokes with **All 727**. Turn **Edge** up and **Damp** down for a longer ring with more attack. A family can be switched while playing. Changes apply on the next strike.

- Nine voices cover two bongos, three congas, two timbales and two agogôs. The other six pads keep their recorded sounds. Enabled families share Tune, Body, Edge and Damp. The same mute groups apply to recorded and modelled sounds.
- On the virtual FM-1's 727 Pads page hit a pad, press OCT+ for Sound, then OCT− to switch its family. Turn the four knobs. OCT+ returns to Pads. The companion offers direct family selection.
- Select a pad, press **Record one pass**, play the selected sound from the next phrase start and listen on the next loop. **Undo pass** restores the lane including its accents, timing and flams. A collision cancels the pass and restores the previous performance.
- 6/8 and 12/8 have twelve rack positions per bar. Each position is a sixteenth in 6/8 and an eighth in 12/8. Two adjacent sixteenths of one sound can share a position in 12/8. Use the guarded one-pass mode for that case.
- Optional Web MIDI uses a selected input on channel 10. Notes 36–50 play the pads. CC 80 calls Next, 81 Hold, 82 Fill, 83 End and 84 a momentary Saludo. Browser support and a controller are required.

## Teach it your own form

Choose one groove and an opening section while stopped. Press **Learn** and conduct. Tap once for the phrase or double-click for the next bar. The part and Energy have independent queues. Yellow shows the part playing. Pink marks what will change. Speaker cones count the pulse. The moving pad drawings follow strikes from the sound engine. Reduced motion disables the spring animation.

**Stage** changes entrances and releases on 13 starred studies. Switch it off to return to the documented parts. The arrangements are original performance experiments based on the study roles in src/score.json. They need listening with players from those scenes.

Call the ending, then choose **Save form**. Learn replaces the previous rehearsal. A form holds up to 128 bars of one groove. Replay follows the initial tempo, part arrivals, fills, Energy, layers, Stage choice and synth settings by bar. Manual part calls leave Replay. **Free** leaves the recorded form available.

Keep **.cpform** and the underlying **.cpshow** together. The form omits audio, individual finger hits, mid-bar knob movements, tempo rides and spoken dedications. Save drum edits in the show. The browser rehearsal has no dedicated FM-1 flash slot. Written scores keep their own form controls.

The meter displays digital dBFS. The player runs offline and never installs firmware.
