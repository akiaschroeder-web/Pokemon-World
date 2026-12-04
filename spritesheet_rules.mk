OBJEVENTGFXDIR := graphics/object_events/pics

$(OBJEVENTGFXDIR)/people/brendan/walking.4bpp: %.4bpp: %.png
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/brendan/running.4bpp: %.4bpp: %.png
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/may/walking.4bpp: %.4bpp: %.png
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/may/running.4bpp: %.4bpp: %.png
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/ruby_sapphire_brendan/walking.4bpp: %.4bpp: %.png
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/ruby_sapphire_brendan/running.4bpp: %.4bpp: %.png
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/ruby_sapphire_may/walking.4bpp: %.4bpp: %.png
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/ruby_sapphire_may/running.4bpp: %.4bpp: %.png
	$(GFX) $< $@ -mwidth 2 -mheight 4

# Pokémon World: Lucas and Dawn as player characters
$(OBJEVENTGFXDIR)/people/lucas/walking.4bpp: %.4bpp: %.png
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/lucas/running.4bpp: %.4bpp: %.png
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/dawn/walking.4bpp: %.4bpp: %.png
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/dawn/running.4bpp: %.4bpp: %.png
	$(GFX) $< $@ -mwidth 2 -mheight 4

# Pokémon World: Ethan and Kris (Heart & Soul's player characters)
$(OBJEVENTGFXDIR)/people/ethan_hns/walking.4bpp: %.4bpp: %.png
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/ethan_hns/running.4bpp: %.4bpp: %.png
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/kris_hns/walking.4bpp: %.4bpp: %.png
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/kris_hns/running.4bpp: %.4bpp: %.png
	$(GFX) $< $@ -mwidth 2 -mheight 4

# Pokémon World: Hilbert, Hilda, Lyra, Nate and Rosa (tools/pokemon_world/new_designs.py)
# These sheets also depend on this file: they were first built with the generic rule (scrambled), and
# the web build's CI cache kept those .4bpp files after these rules were added, because the PNGs never
# changed. With this file as a prerequisite, a change to a rule here rebuilds its sheets.
$(OBJEVENTGFXDIR)/people/hilbert/walking.4bpp: %.4bpp: %.png spritesheet_rules.mk
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/hilbert/running.4bpp: %.4bpp: %.png spritesheet_rules.mk
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/hilda/walking.4bpp: %.4bpp: %.png spritesheet_rules.mk
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/hilda/running.4bpp: %.4bpp: %.png spritesheet_rules.mk
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/lyra/walking.4bpp: %.4bpp: %.png spritesheet_rules.mk
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/lyra/running.4bpp: %.4bpp: %.png spritesheet_rules.mk
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/nate/walking.4bpp: %.4bpp: %.png spritesheet_rules.mk
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/nate/running.4bpp: %.4bpp: %.png spritesheet_rules.mk
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/rosa/walking.4bpp: %.4bpp: %.png spritesheet_rules.mk
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/rosa/running.4bpp: %.4bpp: %.png spritesheet_rules.mk
	$(GFX) $< $@ -mwidth 2 -mheight 4

# Pokémon World: Ruby and Sapphire's Brendan and May as player outfits (walking + running in one array)
$(OBJEVENTGFXDIR)/people/ruby_sapphire_brendan/walking.4bpp: %.4bpp: %.png spritesheet_rules.mk
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/ruby_sapphire_brendan/running.4bpp: %.4bpp: %.png spritesheet_rules.mk
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/ruby_sapphire_may/walking.4bpp: %.4bpp: %.png spritesheet_rules.mk
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/ruby_sapphire_may/running.4bpp: %.4bpp: %.png spritesheet_rules.mk
	$(GFX) $< $@ -mwidth 2 -mheight 4

# Pokémon World: Omega Ruby / Alpha Sapphire's Brendan and May as player outfits
$(OBJEVENTGFXDIR)/people/oras_brendan/walking.4bpp: %.4bpp: %.png spritesheet_rules.mk
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/oras_brendan/running.4bpp: %.4bpp: %.png spritesheet_rules.mk
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/oras_may/walking.4bpp: %.4bpp: %.png spritesheet_rules.mk
	$(GFX) $< $@ -mwidth 2 -mheight 4

$(OBJEVENTGFXDIR)/people/oras_may/running.4bpp: %.4bpp: %.png spritesheet_rules.mk
	$(GFX) $< $@ -mwidth 2 -mheight 4
