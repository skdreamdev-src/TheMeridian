# Evidence: the game, rendered

Captured 2026-12-04 by the full-campaign autoplay on the **packaged Windows Development build**, with rendering on (`Tools/Build/RunAutoplay.ps1 -GameExe ... -Capture ...`): **450/450 steps passed** in this run. The autoplay plays the real game: the same character, controls, collision, quests and saves a player uses.

**Read this first:**
- **What it is:** graybox. The levels are blockout geometry (boxes, cylinders, cones) with flat colours. The only real art is the first original Blender prop (the Meridian gate ring) and one CC0 asset.
- **How it was rendered:** an Intel UHD 630 (integrated graphics) over Remote Desktop, at the engine's default settings. The engine fell back to DirectX 11 (SM5), so there is no Lumen or virtual shadow maps. This shows **function and layout, not final visuals or performance.**
- **Video timing:** the integrated graphics drew only a few frames per second, so motion is choppy. Each clip plays at the rate its frames were captured, so its length is the real game time.
- **Teleports:** where the autoplay jumps the camera between two places, it is moving to the next test point.

## Video

All clips joined: [video/highlights.mp4](video/highlights.mp4)

### Swimming (Deep Blue)

The diver kicks off the settlement floor (Jump), rises and swims in through the doorway of a ruin chamber no diver in boots can reach.

![Swimming (Deep Blue)](previews/01_swimming.gif)

Full clip: [video/01_swimming.mp4](video/01_swimming.mp4) (6 s of game time, 16 frames at about 2.8 per second)

### The submersible, on vehicle assist

Vehicle assist flies the piloted submersible down the pressure canyon, between the walls and past the rock shelf, and docks at the observatory airlock.

![The submersible, on vehicle assist](previews/02_submersible.gif)

Full clip: [video/02_submersible.mp4](video/02_submersible.mp4) (16 s of game time, 46 frames at about 2.9 per second)

### Driving the Last Train

Full power into the 30 km/h curve over the ice: Mara warns about the limit, the wheels slip and the emergency brake stops the train. Nothing worse happens.

![Driving the Last Train](previews/03_train.gif)

Full clip: [video/03_train.mp4](video/03_train.mp4) (24 s of game time, 66 frames at about 2.7 per second)

### Real gravity (the Turning Room)

The floor plate turns the Wayfinder's own gravity: the view rolls over, they fall to the ceiling, walk it upside down over the pit and drop onto the far floor.

![Real gravity (the Turning Room)](previews/04_real_gravity.gif)

Full clip: [video/04_real_gravity.mp4](video/04_real_gravity.mp4) (6 s of game time, 12 frames at about 2.1 per second)

### The House pursuit

Seen in the family wing, the presence gives chase (reduced intensity: slower); the escape is back through the hidden doorway into the library.

![The House pursuit](previews/05_house_pursuit.gif)

Full clip: [video/05_house_pursuit.mp4](video/05_house_pursuit.mp4) (20 s of game time, 56 frames at about 2.8 per second)

### The guardian chase (Primeval)

Seen from fourteen metres, the tyrannosaur charges; the escape is the two-metre rock gap, too narrow for it.

![The guardian chase (Primeval)](previews/06_guardian_chase.gif)

Full clip: [video/06_guardian_chase.mp4](video/06_guardian_chase.mp4) (27 s of game time, 75 frames at about 2.8 per second)

## Found by the rendered run

The headless test runs never draw the screen, so looking at the rendered runs found presentation bugs that no test could. These are fixed, and the same moments are shown before and after.

**The HUD showed raw IDs as quest and objective titles**

| Before | After |
|---|---|
| ![before](found/before_015_portal_travel_echoes_loaded_arrival_completed.jpg) | ![after](stills/021_portal_travel_echoes_loaded_arrival_completed.jpg) |

**The top-right readouts overlapped (Predator over Air, Depth over the message)**

| Before | After |
|---|---|
| ![before](found/before_162_light_pull_the_lure_lever_and_the_lamp_out_on_.jpg) | ![after](stills/219_light_pull_the_lure_lever_and_the_lamp_out_on_.jpg) |

**The credits were photographed on their first frame, before the wrapped text laid out**

| Before | After |
|---|---|
| ![before](found/before_365_credits_screen_main_menu_.jpg) | ![after](stills/445_credits_screen_main_menu_.jpg) |

**The Field Book's map labels piled up in the hub (now placed so none overlap)**

| Before | After |
|---|---|
| ![before](found/before_012_field_book_map_north_up_sketch_nearby_landmark.jpg) | ![after](stills/012_field_book_map_north_up_sketch_nearby_landmark.jpg) |

**The hub console said '0 of 1 main missions' for the Meridian, and the widest tab lost its [ ] marker**

| Before | After |
|---|---|
| ![before](found/before_014_field_book_hub_console_every_route_with_its_sta.jpg) | ![after](stills/014_field_book_hub_console_every_route_with_its_sta.jpg) |

**White HUD text vanished over a bright floor (every line now has a soft dark plate)**

| Before | After |
|---|---|
| ![before](found/before_091_play_the_hidden_broadcast_hidden_broadcast_comp.jpg) | ![after](stills/094_play_the_hidden_broadcast_hidden_broadcast_comp.jpg) |

**A quest title made from its ID lost its apostrophe ('Drivers Log')**

| Before | After |
|---|---|
| ![before](found/before_238_bring_it_back_to_ilya_the_driver_s_logbook_comp.jpg) | ![after](stills/256_bring_it_back_to_ilya_the_driver_s_logbook_comp.jpg) |

## Screenshots

Each one is the moment an autoplay step passed. The caption is that step's name in the run report.

**Main menu at launch, in the latest save's settings; Continue offered for the save in slot 1**

![Main menu at launch, in the latest save's settings; Continue offered for the save in slot 1](stills/000_main_menu_at_launch_in_the_latest_save_s_settin.jpg)

**Field Book: the Tab / View key opens the journal and pauses; reading it does the optional journal review**

![Field Book: the Tab / View key opens the journal and pauses; reading it does the optional journal review](stills/011_field_book_the_tab_view_key_opens_the_journal.jpg)

**Field Book map: north-up sketch, nearby landmarks found, the open objective marked with a direction**

![Field Book map: north-up sketch, nearby landmarks found, the open objective marked with a direction](stills/012_field_book_map_north_up_sketch_nearby_landmark.jpg)

**Field Book hub console: every route with its state, the station log**

![Field Book hub console: every route with its state, the station log](stills/014_field_book_hub_console_every_route_with_its_sta.jpg)

**Portal travel: Echoes loaded, arrival completed**

![Portal travel: Echoes loaded, arrival completed](stills/021_portal_travel_echoes_loaded_arrival_completed.jpg)

**Field Book inventory in Echoes: the survey notes in words; category filter and search; places walked past are on the map**

![Field Book inventory in Echoes: the survey notes in words; category filter and search; places walked past are on the map](stills/030_field_book_inventory_in_echoes_the_survey_notes.jpg)

**Memory Vision at the sealing anchor (activation cue; the wall attempt played the fail cue)**

![Memory Vision at the sealing anchor (activation cue; the wall attempt played the fail cue)](stills/035_memory_vision_at_the_sealing_anchor_activation_.jpg)

**Memory Vision on the tablet: carried up out of the archive as the water rose**

![Memory Vision on the tablet: carried up out of the archive as the water rose](stills/049_memory_vision_on_the_tablet_carried_up_out_of_t.jpg)

**The last expedition cache, under the instrument (Expedition Caches start)**

![The last expedition cache, under the instrument (Expedition Caches start)](stills/051_the_last_expedition_cache_under_the_instrument_.jpg)

**The navigation table opens the Field Book on the hub console: Last Signal is open and leads to its first mission**

![The navigation table opens the Field Book on the hub console: Last Signal is open and leads to its first mission](stills/060_the_navigation_table_opens_the_field_book_on_the.jpg)

**The archive wing's exhibit is the star plate (the other two outcomes are not shown)**

![The archive wing's exhibit is the star plate (the other two outcomes are not shown)](stills/064_the_archive_wing_s_exhibit_is_the_star_plate_th.jpg)

**Portal travel: Last Signal loaded, arrival completed**

![Portal travel: Last Signal loaded, arrival completed](stills/068_portal_travel_last_signal_loaded_arrival_compl.jpg)

**Signal Hijack the tower door node: the front door opens**

![Signal Hijack the tower door node: the front door opens](stills/083_signal_hijack_the_tower_door_node_the_front_doo.jpg)

**Play the hidden broadcast (Hidden Broadcast complete)**

![Play the hidden broadcast (Hidden Broadcast complete)](stills/094_play_the_hidden_broadcast_hidden_broadcast_comp.jpg)

**Build the repeater on the platform (Drone Salvage complete)**

![Build the repeater on the platform (Drone Salvage complete)](stills/098_build_the_repeater_on_the_platform_drone_salvag.jpg)

**Portal travel: the House loaded, arrival completed**

![Portal travel: the House loaded, arrival completed](stills/107_portal_travel_the_house_loaded_arrival_complet.jpg)

**Spatial Echo again: the hidden doorway shows its outline**

![Spatial Echo again: the hidden doorway shows its outline](stills/118_spatial_echo_again_the_hidden_doorway_shows_its.jpg)

**The pursuit: seen in the family wing it gives chase (reduced intensity: slower); run back through the hidden doorway into the library, where it never follows**

![The pursuit: seen in the family wing it gives chase (reduced intensity: slower); run back through the hidden doorway into the library, where it never follows](stills/122_the_pursuit_seen_in_the_family_wing_it_gives_ch.jpg)

**Touch the sideboard: the same evening (Object Histories complete)**

![Touch the sideboard: the same evening (Object Histories complete)](stills/131_touch_the_sideboard_the_same_evening_object_hi.jpg)

**Wind the gallery clock: it strikes five (the Clock Mechanism complete)**

![Wind the gallery clock: it strikes five (the Clock Mechanism complete)](stills/134_wind_the_gallery_clock_it_strikes_five_the_clo.jpg)

**Portal travel: Wild Earth loaded, arrival completed**

![Portal travel: Wild Earth loaded, arrival completed](stills/144_portal_travel_wild_earth_loaded_arrival_comple.jpg)

**Inspect the blocked corridor (4.1 complete, Field Ecology unlocked)**

![Inspect the blocked corridor (4.1 complete, Field Ecology unlocked)](stills/148_inspect_the_blocked_corridor_4_1_complete_fiel.jpg)

**Walk up to a plover nest: too close, the bird flushes (and the survey says why)**

![Walk up to a plover nest: too close, the bird flushes (and the survey says why)](stills/165_walk_up_to_a_plover_nest_too_close_the_bird_fl.jpg)

**Log the restoration at the station (Habitat Restoration complete)**

![Log the restoration at the station (Habitat Restoration complete)](stills/173_log_the_restoration_at_the_station_habitat_rest.jpg)

**Portal travel: Deep Blue loaded, arrival completed**

![Portal travel: Deep Blue loaded, arrival completed](stills/180_portal_travel_deep_blue_loaded_arrival_complet.jpg)

**File the specimen log at the reef slate (Specimen Log complete)**

![File the specimen log at the reef slate (Specimen Log complete)](stills/189_file_the_specimen_log_at_the_reef_slate_specime.jpg)

**Fit the spare dive plane (Submersible Repair complete)**

![Fit the spare dive plane (Submersible Repair complete)](stills/193_fit_the_spare_dive_plane_submersible_repair_com.jpg)

**Swim up and in through the chamber doorway (real movement): the side quest starts**

![Swim up and in through the chamber doorway (real movement): the side quest starts](stills/197_swim_up_and_in_through_the_chamber_doorway_real.jpg)

**Read the carved mural (side quest complete)**

![Read the carved mural (side quest complete)](stills/199_read_the_carved_mural_side_quest_complete_.jpg)

**5.3 wakes the canyon hunter: it patrols the lip, heard before it is seen (dormant until now)**

![5.3 wakes the canyon hunter: it patrols the lip, heard before it is seen (dormant until now)](stills/211_5_3_wakes_the_canyon_hunter_it_patrols_the_lip_.jpg)

**Light: pull the lure lever, and the lamp out on the south rim draws the hunter away from the submersible**

![Light: pull the lure lever, and the lamp out on the south rim draws the hunter away from the submersible](stills/219_light_pull_the_lure_lever_and_the_lamp_out_on_.jpg)

**Board the submersible: the pilot's seat, the view moves to the hull, the cabin is dry**

![Board the submersible: the pilot's seat, the view moves to the hull, the cabin is dry](stills/222_board_the_submersible_the_pilot_s_seat_the_vie.jpg)

**Pilot (real controls): throttle into the canyon's north wall; the hull scrapes, slows and holds**

![Pilot (real controls): throttle into the canyon's north wall; the hull scrapes, slows and holds](stills/223_pilot_real_controls_throttle_into_the_canyon_.jpg)

**Vehicle assist on: the submersible flies the canyon route by itself without touching rock and docks at the observatory airlock (dry, the dock mix)**

![Vehicle assist on: the submersible flies the canyon route by itself without touching rock and docks at the observatory airlock (dry, the dock mix)](stills/225_vehicle_assist_on_the_submersible_flies_the_can.jpg)

**Portal travel: the rail yard loaded, arrival completed**

![Portal travel: the rail yard loaded, arrival completed](stills/235_portal_travel_the_rail_yard_loaded_arrival_com.jpg)

**Field Book train page aboard: the engine coupled, the crew's trust, the power plan set from the book**

![Field Book train page aboard: the engine coupled, the crew's trust, the power plan set from the book](stills/241_field_book_train_page_aboard_the_engine_coupled.jpg)

**Depart on the Cold plan: the lever puts you in the locomotive cab for the snow pass**

![Depart on the Cold plan: the lever puts you in the locomotive cab for the snow pass](stills/246_depart_on_the_cold_plan_the_lever_puts_you_in_t.jpg)

**Drive (real controls): full power into the curve over the ice; the wheels slip and the emergency brake stops the train, nothing worse**

![Drive (real controls): full power into the curve over the ice; the wheels slip and the emergency brake stops the train, nothing worse](stills/247_drive_real_controls_full_power_into_the_curve.jpg)

**Drive on carefully (power and brake): under the limit on the ice, stop with the cab at the platform, step down at the station**

![Drive on carefully (power and brake): under the limit on the ice, stop with the cab at the platform, step down at the station](stills/248_drive_on_carefully_power_and_brake_under_the_.jpg)

**Bring it back to Ilya (the Driver's Logbook complete)**

![Bring it back to Ilya (the Driver's Logbook complete)](stills/256_bring_it_back_to_ilya_the_driver_s_logbook_comp.jpg)

**Thaw on the Balanced plan: refused, it needs 3 heat, and says how to change the plan**

![Thaw on the Balanced plan: refused, it needs 3 heat, and says how to change the plan](stills/259_thaw_on_the_balanced_plan_refused_it_needs_3_h.jpg)

**Portal travel: the floating archipelago loaded, arrival completed**

![Portal travel: the floating archipelago loaded, arrival completed](stills/285_portal_travel_the_floating_archipelago_loaded_.jpg)

**The third sketch, in the Mirror City (the Cartographer's Sketches complete)**

![The third sketch, in the Mirror City (the Cartographer's Sketches complete)](stills/291_the_third_sketch_in_the_mirror_city_the_cartog.jpg)

**Turn gravity in the ring: fall up onto the island overhead, and the bridge falls with you**

![Turn gravity in the ring: fall up onto the island overhead, and the bridge falls with you](stills/300_turn_gravity_in_the_ring_fall_up_onto_the_islan.jpg)

**Step onto the floor plate (real movement): your own gravity turns, the view rolls over, you land on the ceiling**

![Step onto the floor plate (real movement): your own gravity turns, the view rolls over, you land on the ceiling](stills/305_step_onto_the_floor_plate_real_movement_your_.jpg)

**Walk the ceiling upside down over the pit (real movement) to the ceiling plate: down again, onto the far floor**

![Walk the ceiling upside down over the pit (real movement) to the ceiling plate: down again, onto the far floor](stills/306_walk_the_ceiling_upside_down_over_the_pit_real_.jpg)

**Run the trial (real movement): floor plate, the ceiling gate, ceiling plate, the finish, inside 14 s (side quest complete, best time kept)**

![Run the trial (real movement): floor plate, the ceiling gate, ceiling plate, the finish, inside 14 s (side quest complete, best time kept)](stills/312_run_the_trial_real_movement_floor_plate_the_.jpg)

**In the present, walk toward the buried anchor: the sentinel sees you and the dream folds you back to the door**

![In the present, walk toward the buried anchor: the sentinel sees you and the dream folds you back to the door](stills/344_in_the_present_walk_toward_the_buried_anchor_t.jpg)

**Turn time at the vault lens: the present, and the great bell hangs across the gap**

![Turn time at the vault lens: the present, and the great bell hangs across the gap](stills/348_turn_time_at_the_vault_lens_the_present_and_th.jpg)

**Portal travel: the fern floodplain loaded, arrival completed**

![Portal travel: the fern floodplain loaded, arrival completed](stills/359_portal_travel_the_fern_floodplain_loaded_arriv.jpg)

**Compare the layers: one ash fall under the whole floodplain (Fossil Map complete)**

![Compare the layers: one ash fall under the whole floodplain (Fossil Map complete)](stills/375_compare_the_layers_one_ash_fall_under_the_whole.jpg)

**Read the ash drift (Environment Tracks complete)**

![Read the ash drift (Environment Tracks complete)](stills/378_read_the_ash_drift_environment_tracks_complete_.jpg)

**Field Study on the Brachiosaurus pair from thirteen metres: filed, not disturbed**

![Field Study on the Brachiosaurus pair from thirteen metres: filed, not disturbed](stills/380_field_study_on_the_brachiosaurus_pair_from_thirt.jpg)

**Walk up close to the Stegosaurus: it turns side-on, raises its tail and swings it as a warning (never harms)**

![Walk up close to the Stegosaurus: it turns side-on, raises its tail and swings it as a warning (never harms)](stills/383_walk_up_close_to_the_stegosaurus_it_turns_side_.jpg)

**Field Study on the Spinosaurus at the river mouth: filed with its interpretation labelled (roster complete)**

![Field Study on the Spinosaurus at the river mouth: filed with its interpretation labelled (roster complete)](stills/385_field_study_on_the_spinosaurus_at_the_river_mout.jpg)

**Field Study on the small dromaeosaur: labelled at its true size**

![Field Study on the small dromaeosaur: labelled at its true size](stills/402_field_study_on_the_small_dromaeosaur_labelled_a.jpg)

**The chase: seen far off, the guardian charges; run east through the rock gap (real movement), too narrow for it, and it gives up**

![The chase: seen far off, the guardian charges; run east through the rock gap (real movement), too narrow for it, and it gives up](stills/409_the_chase_seen_far_off_the_guardian_charges_r.jpg)

**The epilogue reflects this playthrough: the ending, the anchors, the star plate, the lit market, the released House, the corridor, the station, the crew, the reflection, the nests, the oldest fracture**

![The epilogue reflects this playthrough: the ending, the anchors, the star plate, the lit market, the released House, the corridor, the station, the crew, the reflection, the nests, the oldest fracture](stills/426_the_epilogue_reflects_this_playthrough_the_endi.jpg)

**Credits screen (main menu)**

![Credits screen (main menu)](stills/445_credits_screen_main_menu_.jpg)
