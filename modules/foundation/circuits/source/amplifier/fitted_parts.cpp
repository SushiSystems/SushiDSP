/**************************************************************************/
/* fitted_parts.cpp                                                       */
/**************************************************************************/
/*                          This file is part of:                         */
/*                                SushiDSP                                */
/*                https://github.com/SushiSystems/SushiDSP                */
/*                         https://sushisystems.io                        */
/**************************************************************************/
/* Copyright (c) 2026-present Mustafa Garip & Sushi Systems               */
/*                                                                        */
/* Licensed under the Apache License, Version 2.0 (the "License"); you    */
/* may not use this file except in compliance with the License. You may   */
/* obtain a copy of the License at                                        */
/*                                                                        */
/*     https://www.apache.org/licenses/LICENSE-2.0                        */
/*                                                                        */
/* Unless required by applicable law or agreed to in writing, software    */
/* distributed under the License is distributed on an "AS IS" BASIS,      */
/* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or        */
/* implied. See the License for the specific language governing           */
/* permissions and limitations under the License.                         */
/**************************************************************************/

/**
 * @file fitted_parts.cpp
 * @brief Implements how each network's and each stage's parts pass over a bench.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/circuits/amplifier/fitted_parts.hpp>

#include <array>
#include <cstddef>

#include <SushiDSP/foundation/circuits/amplifier/power_tube_change.hpp>
#include <SushiDSP/foundation/core/part_group.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Fits a double triode.
        void fit_triode(const PartGroup& fit, TriodeKind& tube)
        {
            tube = fit.choice("tube", "Tube", triode_names(), tube);
        }

        /// @brief Fits what stands around a common-cathode triode.
        void fit_circuit(const PartGroup& fit, TriodeCircuit& circuit)
        {
            fit_triode(fit, circuit.tube);
            circuit.supply_volts =
                fit.figure("supply", "Supply", PartKind::Voltage, circuit.supply_volts);
            circuit.plate_resistor_ohms =
                fit.resistor("plate_resistor", "Plate resistor", circuit.plate_resistor_ohms);
            circuit.cathode_resistor_ohms =
                fit.resistor("cathode_resistor", "Cathode resistor", circuit.cathode_resistor_ohms);
        }

        /// @brief Returns how far a plate moves from end to end.
        float full_travel(const PowerTubePreset& tubes)
        {
            return tubes.plate_swing.headroom_to_supply_volts +
                   tubes.plate_swing.headroom_to_bottom_volts;
        }
    } // namespace

    BiasedTriodeComponents fitted(PartBench& bench, const std::string& group,
                                  BiasedTriodeComponents drawn)
    {
        const PartGroup fit(bench, group);
        fit_circuit(fit, drawn.circuit);

        // A switch hands the stage other bypasses later, so it keeps the change and not the value.
        fit.capacitor("cathode_capacitor", "Cathode capacitor", drawn.bypass.capacitor_farads);
        fit.resistor("bypass_resistor", "Cathode capacitor's resistor", drawn.bypass.series_ohms);
        drawn.bypass_change = {fit.ratio("cathode_capacitor"), fit.ratio("bypass_resistor")};
        return drawn;
    }

    PlateFeedbackComponents fitted(PartBench& bench, const std::string& group,
                                   PlateFeedbackComponents drawn)
    {
        const PartGroup fit(bench, group);
        fit_circuit(fit, drawn.circuit);
        drawn.input_ohms = fit.resistor("input_resistor", "Input resistor", drawn.input_ohms);
        drawn.grid_leak_ohms = fit.resistor("grid_leak", "Grid leak", drawn.grid_leak_ohms);
        drawn.feedback_ohms =
            fit.resistor("feedback_resistor", "Feedback resistor", drawn.feedback_ohms);
        return drawn;
    }

    CoupledDividerComponents fitted(PartBench& bench, const std::string& group,
                                    CoupledDividerComponents drawn)
    {
        const PartGroup fit(bench, group);
        drawn.source_farads =
            fit.capacitor("plate_capacitor", "Capacitor on the plate", drawn.source_farads);
        drawn.coupling_farads =
            fit.capacitor("coupling_capacitor", "Coupling capacitor", drawn.coupling_farads);
        drawn.coupled_shunt_ohms =
            fit.resistor("load_resistor", "Resistor behind it", drawn.coupled_shunt_ohms);
        drawn.series_ohms = fit.resistor("series_resistor", "Series resistor", drawn.series_ohms);
        drawn.series_farads =
            fit.capacitor("treble_capacitor", "Treble capacitor", drawn.series_farads);
        drawn.shunt_ohms = fit.resistor("shunt_resistor", "Resistor to ground", drawn.shunt_ohms);
        drawn.shunt_farads =
            fit.capacitor("shunt_capacitor", "Capacitor to ground", drawn.shunt_farads);
        drawn.stopper_ohms = fit.resistor("grid_stopper", "Grid stopper", drawn.stopper_ohms);
        drawn.grid_leak_ohms = fit.resistor("grid_leak", "Grid leak", drawn.grid_leak_ohms);
        return drawn;
    }

    GainControlComponents fitted(PartBench& bench, const std::string& group,
                                 GainControlComponents drawn)
    {
        const PartGroup fit(bench, group);
        drawn.coupling_farads =
            fit.capacitor("coupling_capacitor", "Coupling capacitor", drawn.coupling_farads);
        drawn.coupled_shunt_ohms =
            fit.resistor("load_resistor", "Resistor behind it", drawn.coupled_shunt_ohms);
        drawn.series_ohms = fit.resistor("series_resistor", "Series resistor", drawn.series_ohms);
        drawn.series_farads =
            fit.capacitor("treble_capacitor", "Treble capacitor", drawn.series_farads);
        drawn.track_shunt_ohms =
            fit.resistor("track_resistor", "Resistor beside the pot", drawn.track_shunt_ohms);
        drawn.potentiometer_ohms = fit.pot("pot", "Pot", drawn.potentiometer_ohms);
        drawn.bright_farads =
            fit.capacitor("bright_capacitor", "Bright capacitor", drawn.bright_farads);
        drawn.bright_shunt_ohms =
            fit.resistor("bright_resistor", "Resistor beside it", drawn.bright_shunt_ohms);
        drawn.stopper_ohms = fit.resistor("grid_stopper", "Grid stopper", drawn.stopper_ohms);
        drawn.grid_leak_ohms = fit.resistor("grid_leak", "Grid leak", drawn.grid_leak_ohms);
        return drawn;
    }

    LoadedToneStackComponents fitted(PartBench& bench, const std::string& group,
                                     LoadedToneStackComponents drawn)
    {
        const PartGroup fit(bench, group);
        drawn.source_shunt_ohms =
            fit.resistor("input_resistor", "Resistor at the input", drawn.source_shunt_ohms);
        drawn.source_shunt_farads =
            fit.capacitor("input_capacitor", "Capacitor at the input", drawn.source_shunt_farads);
        drawn.source_shunt_series_ohms =
            fit.resistor("input_capacitor_resistor", "Resistor in series with it",
                         drawn.source_shunt_series_ohms);
        drawn.treble_farads =
            fit.capacitor("treble_capacitor", "Treble capacitor", drawn.treble_farads);
        drawn.slope_ohms = fit.resistor("slope_resistor", "Slope resistor", drawn.slope_ohms);
        drawn.bass_farads = fit.capacitor("bass_capacitor", "Bass capacitor", drawn.bass_farads);
        drawn.middle_farads =
            fit.capacitor("middle_capacitor", "Middle capacitor", drawn.middle_farads);
        drawn.treble_pot_ohms = fit.pot("treble_pot", "Treble pot", drawn.treble_pot_ohms);
        drawn.treble_foot_ohms =
            fit.resistor("treble_foot", "Resistor under the treble pot", drawn.treble_foot_ohms);
        drawn.bass_pot_ohms = fit.pot("bass_pot", "Bass pot", drawn.bass_pot_ohms);
        drawn.middle_pot_ohms = fit.pot("middle_pot", "Middle pot", drawn.middle_pot_ohms);
        drawn.middle_shunt_ohms = fit.resistor("middle_resistor", "Resistor beside the middle pot",
                                               drawn.middle_shunt_ohms);
        drawn.wiper_shunt_ohms =
            fit.resistor("wiper_resistor", "Resistor on the wiper", drawn.wiper_shunt_ohms);
        drawn.wiper_shunt_farads =
            fit.capacitor("wiper_capacitor", "Capacitor on the wiper", drawn.wiper_shunt_farads);
        drawn.series_ohms = fit.resistor("series_resistor", "Series resistor", drawn.series_ohms);
        drawn.volume_pot_ohms = fit.pot("volume_pot", "Volume pot", drawn.volume_pot_ohms);
        drawn.bright_farads =
            fit.capacitor("bright_capacitor", "Bright capacitor", drawn.bright_farads);
        drawn.stopper_ohms = fit.resistor("grid_stopper", "Grid stopper", drawn.stopper_ohms);
        drawn.grid_leak_ohms = fit.resistor("grid_leak", "Grid leak", drawn.grid_leak_ohms);
        return drawn;
    }

    MasterControlComponents fitted(PartBench& bench, const std::string& group,
                                   MasterControlComponents drawn)
    {
        const PartGroup fit(bench, group);
        drawn.coupling_farads =
            fit.capacitor("coupling_capacitor", "Coupling capacitor", drawn.coupling_farads);
        drawn.series_ohms = fit.resistor("series_resistor", "Series resistor", drawn.series_ohms);
        drawn.leg_farads = fit.capacitor("treble_capacitor", "Treble capacitor", drawn.leg_farads);
        drawn.leg_ohms = fit.resistor("treble_resistor", "Resistor behind it", drawn.leg_ohms);
        drawn.pot_ohms = fit.pot("pot", "Pot", drawn.pot_ohms);
        drawn.load_series_ohms =
            fit.resistor("output_resistor", "Resistor behind the pot", drawn.load_series_ohms);
        return drawn;
    }

    SliderBusEqualizer::Components fitted(PartBench& bench, const std::string& group,
                                          SliderBusEqualizer::Components drawn)
    {
        struct Names
        {
                const char* resistor;
                const char* resistor_label;
                const char* capacitor;
                const char* capacitor_label;
                const char* inductor;
                const char* inductor_label;
        };
        static constexpr std::array<Names, SliderBusEqualizer::K_BAND_COUNT> K_NAMES{{
            {"resistor_1", "Band 1 resistor", "capacitor_1", "Band 1 capacitor", "inductor_1",
             "Band 1 inductor"},
            {"resistor_2", "Band 2 resistor", "capacitor_2", "Band 2 capacitor", "inductor_2",
             "Band 2 inductor"},
            {"resistor_3", "Band 3 resistor", "capacitor_3", "Band 3 capacitor", "inductor_3",
             "Band 3 inductor"},
            {"resistor_4", "Band 4 resistor", "capacitor_4", "Band 4 capacitor", "inductor_4",
             "Band 4 inductor"},
            {"resistor_5", "Band 5 resistor", "capacitor_5", "Band 5 capacitor", "inductor_5",
             "Band 5 inductor"},
        }};
        const PartGroup fit(bench, group);
        for (std::size_t band = 0; band < K_NAMES.size(); ++band)
        {
            SliderBusTrap& trap = drawn.traps[band];
            trap.resistance_ohms = fit.resistor(K_NAMES[band].resistor,
                                                K_NAMES[band].resistor_label, trap.resistance_ohms);
            trap.capacitance_farads = fit.capacitor(
                K_NAMES[band].capacitor, K_NAMES[band].capacitor_label, trap.capacitance_farads);
            trap.inductance_henries = fit.inductor(
                K_NAMES[band].inductor, K_NAMES[band].inductor_label, trap.inductance_henries);
        }
        drawn.slider_ohms = fit.pot("sliders", "Sliders", drawn.slider_ohms);
        drawn.input_ohms = fit.resistor("input_resistor", "Input resistor", drawn.input_ohms);
        drawn.feedback_ohms =
            fit.resistor("feedback_resistor", "Feedback resistor", drawn.feedback_ohms);
        return drawn;
    }

    FmvComponents fitted(PartBench& bench, const std::string& group, FmvComponents drawn)
    {
        const PartGroup fit(bench, group);
        const auto set = [](float& part, double value)
        {
            part = static_cast<float>(value);
        };
        set(drawn.treble_capacitor_farads,
            fit.capacitor("treble_capacitor", "Treble capacitor", drawn.treble_capacitor_farads));
        set(drawn.bass_capacitor_farads,
            fit.capacitor("bass_capacitor", "Bass capacitor", drawn.bass_capacitor_farads));
        set(drawn.middle_capacitor_farads,
            fit.capacitor("middle_capacitor", "Middle capacitor", drawn.middle_capacitor_farads));
        set(drawn.slope_resistor_ohms,
            fit.resistor("slope_resistor", "Slope resistor", drawn.slope_resistor_ohms));
        set(drawn.bass_potentiometer_ohms,
            fit.pot("bass_pot", "Bass pot", drawn.bass_potentiometer_ohms));
        set(drawn.middle_potentiometer_ohms,
            fit.pot("middle_pot", "Middle pot", drawn.middle_potentiometer_ohms));
        set(drawn.treble_potentiometer_ohms,
            fit.pot("treble_pot", "Treble pot", drawn.treble_potentiometer_ohms));
        return drawn;
    }

    PowerTubePreset fitted(PartBench& bench, const std::string& group, const PowerTubePreset& drawn,
                           PowerTubeKind drawn_kind)
    {
        const PartGroup fit(bench, group);
        const PowerTubeKind kind = fit.choice("tubes", "Tubes", power_tube_names(), drawn_kind);
        const float bias = fit.figure("bias", "Bias", PartKind::Voltage, drawn.cathode_bias_volts);
        return with_power_tubes(drawn, drawn_kind, kind, bias / drawn.cathode_bias_volts);
    }

    OutputTransformerComponents fitted(PartBench& bench, OutputTransformerComponents drawn)
    {
        const PartGroup fit(bench, "Output transformer");
        drawn.low_rolloff_hz =
            fit.figure("bass_corner", "Bass corner", PartKind::Frequency, drawn.low_rolloff_hz);
        drawn.leakage_hz =
            fit.figure("treble_corner", "Treble corner", PartKind::Frequency, drawn.leakage_hz);
        drawn.saturation_drive = fit.figure("core_drive", "Drive into the core", PartKind::Amount,
                                            drawn.saturation_drive);
        return drawn;
    }

    SupplySag fitted(PartBench& bench, SupplySag drawn)
    {
        const PartGroup fit(bench, "Power supply");
        drawn.amount = fit.figure("sag", "Sag", PartKind::Amount, drawn.amount);
        drawn.recovery_seconds =
            fit.figure("recovery", "Recovery time", PartKind::Amount, drawn.recovery_seconds);
        return drawn;
    }

    PowerAmplifierComponents fitted(PartBench& bench, PowerAmplifierComponents drawn)
    {
        const PartGroup inverter(bench, "Phase inverter");
        fit_triode(inverter, drawn.inverter.tube);
        drawn.inverter.supply_volts =
            inverter.figure("supply", "Supply", PartKind::Voltage, drawn.inverter.supply_volts);
        drawn.inverter.plate_a_ohms =
            inverter.resistor("plate_resistor_a", "Plate resistor A", drawn.inverter.plate_a_ohms);
        drawn.inverter.plate_b_ohms =
            inverter.resistor("plate_resistor_b", "Plate resistor B", drawn.inverter.plate_b_ohms);
        drawn.inverter.cathode_ohms =
            inverter.resistor("cathode_resistor", "Cathode resistor", drawn.inverter.cathode_ohms);
        drawn.inverter.tail_ohms =
            inverter.resistor("tail_resistor", "Tail resistor", drawn.inverter.tail_ohms);

        for (TubePair& pair : drawn.tube_pairs)
        {
            // The share is a scale on the plates' full travel, and new tubes keep the scale.
            const float drawn_travel = full_travel(pair.tubes);
            pair.tubes = fitted(bench, pair.place, pair.tubes, pair.kind);
            pair.output_share *= full_travel(pair.tubes) / drawn_travel;
        }
        drawn.transformer = fitted(bench, drawn.transformer);
        for (SupplySag& supply : drawn.supplies)
        {
            supply = fitted(bench, supply);
        }

        const PartGroup speaker(bench, "Speaker");
        drawn.speaker.resonance_hz = speaker.figure("resonance", "Resonance", PartKind::Frequency,
                                                    drawn.speaker.resonance_hz);
        drawn.speaker.resonance_ratio =
            speaker.figure("resonance_height", "Height of the resonance", PartKind::Amount,
                           drawn.speaker.resonance_ratio);
        drawn.speaker.inductive_hz =
            speaker.figure("voice_coil", "Where the voice coil rises", PartKind::Frequency,
                           drawn.speaker.inductive_hz);
        return drawn;
    }

    OpenLoopPowerComponents fitted(PartBench& bench, OpenLoopPowerComponents drawn)
    {
        // New tubes keep the scale of the drawn plates.
        drawn.inverter = fitted(bench, drawn.inverter);
        drawn.tubes = fitted(bench, "Power tubes", drawn.tubes, drawn.kind);
        drawn.transformer = fitted(bench, drawn.transformer);
        drawn.supply = fitted(bench, drawn.supply);
        return drawn;
    }
} // namespace SushiDSP
