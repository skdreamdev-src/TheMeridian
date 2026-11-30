# World State Matrix

Use explicit, versioned state keys. This table is a starting point; Claude must implement only the states required by the active milestone.

| State key | Type | Set by | Visible consequence |
|---|---|---|---|
| `Anchor_Echoes_Restored` | bool | World 1 finale | Archive wing opens in Meridian |
| `Anchor_LastSignal_Restored` | bool | World 2 finale | More Meridian power and transit options |
| `House_MemoryThread_Resolved` | enum | World 3 | Character and hub dialogue changes |
| `WildEarth_Corridor_Status` | enum | World 4 | Wildlife route and research display changes |
| `DeepBlue_Station_Status` | enum | World 5 | Submersible and research services improve |
| `Train_Crew_Trust` | int/range | World 6 story | Passenger scenes and available support |
| `Dreamwalker_RuleMastery` | enum | World 7 finale | Unlocks final Convergence interaction |
| `Primeval_Evidence_Set` | set | World 8 missions | Determines what the player knows before finale |
| `Convergence_Choice` | enum | Finale | Selects ending branch |

Do not use hidden booleans with unclear names. Every state requires documentation, save handling, migration behavior, and at least one test.
