# Vehicle Design — The Last Train

## Narrative and gameplay role
The Last Train is acquired in World 6 and becomes a mobile field base. It transports survivors, equipment and research teams. It is not the inter-world portal hub; The Meridian performs that function.

## Vehicle design goals
- Believable locomotive and carriage engineering.
- Original silhouette and industrial design language; no copied famous train or franchise styling.
- Readable player access: doors, steps, handrails, maintenance panels, couplers and carriage purpose.
- Exterior and interior layouts must agree.
- Modular carriages share a documented attachment standard.

## Core consist
1. **Locomotive / Power:** traction, energy distribution, controls, maintenance access.
2. **Passenger Carriage:** bunks, shared table, storage, conversation areas and passenger routines.
3. **Workshop:** repair benches, tool storage and craft/upgrade stations.
4. **Cargo:** supplies, mission containers and loadout storage.
5. **Field Laboratory:** research benches, sample lockers, map wall and equipment for Wild Earth/Primeval.

## Player interactions
- Review route and switch choice at the route console.
- Allocate power between propulsion, heating, lights and workshop.
- Perform short maintenance tasks with readable feedback.
- Talk with passengers and observe their routines.
- Install/upgrade a carriage module at a safe yard.
- Prepare field equipment before leaving the train.

## Movement and camera
Train motion must communicate weight. Camera shake is low and configurable. Interior props use controlled attachment/physics to avoid jitter. Use a guided rail spline or robust rail movement system for the first release; do not build a full railroad simulator unless later approved.

## Asset and model requirements
- Locomotive: body shell, cab, wheel/bogie assemblies, lights, buffers/couplers, undercarriage, brake hardware, accessible panels.
- Carriages: consistent length/width/height rules, bogies, doors, steps, windows, roof details and attach points.
- Interiors: seats/bunks, tables, storage, heating, lighting, signage, door collision and walkable navigation.
- Damage states: material/mesh variants for repairable parts; avoid destructive simulation for every component.

## Audio identity
Distinct layers: wheel/rail cadence, engine/power hum, acceleration, brake application/release, coupler impacts, carriage vibration, interior room tone, roof rain/snow, wind leakage, station PA and passenger dialogue. Use speed and carriage context to drive mix parameters. Never loop one short wheel sound as the entire train.

## First vertical-slice test
One locomotive/carriage pair, short rail route, functional camera, one station stop, one maintenance task, one passenger interaction, one upgrade, save/load at a safe stop and target-hardware profiling.
