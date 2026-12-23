---
name: figure
description: "Review a figure's reading card or check a legacy render. Use archify for new diagrams and replacements."
---

# Check a figure

Use the `archify` skill for new or replacement diagrams. Follow the
[figure procedure](../../../AGENT_REFERENCE.md#figures-hard-rule).

1. Check each label against the source. Compare both language versions when available.
2. Place the card directly below the image. Use the language of the page.
   Write for newcomers. Keep the evidence precise enough for a scientist to verify.
3. Keep the card open. Give each item its own paragraph.

```markdown
<details open>
<summary>How to read this figure</summary>

**Takeaway.** State the main result in one simple sentence.

**How to read.** Explain the direction, symbols and labels.

**Not shown.** Name the limits of the drawing.

**Evidence.** Cite the source or command. Mark checks (v) and open questions ⚠.

</details>
```

For Portuguese, use *Como ler esta figura*, *Em uma frase*, *Como ler*, *Fora da figura* and *Evidência*.

## Existing renders

Use `/drawings-refresh` for stale renders. For legacy charts, check the unit and the
`%% data:` reference against the measurement table. For other plots, cite the input data and plot script.
Never edit a rendered image by hand. Follow the proposal review procedure for changes under `pubs/proposal/`.
