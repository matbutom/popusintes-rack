#include "Popusintes.hpp"

// atenu: atenuador pasivo doble
// version virtual de https://github.com/piruetasxyz/atenu
// cada canal es un divisor de voltaje: salida = entrada * perilla
// la perilla va de 0 (silencio) a 1 (la misma senal)
// no amplifica ni invierte
// como en la placa, sin cable en la entrada la salida queda en 0V

// modulo
struct AtenuModulo : Module
{
    enum ParamIds
    {
        PARAM_ATENUACION_A,
        PARAM_ATENUACION_B,
        NUM_PARAMS,
    };

    enum InputIds
    {
        ENTRADA_A,
        ENTRADA_B,
        NUM_INPUTS,
    };

    enum OutputIds
    {
        SALIDA_A,
        SALIDA_B,
        NUM_OUTPUTS,
    };

    enum LightsIds
    {
        NUM_LIGHTS,
    };

    AtenuModulo()
    {
        config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);

        // rango 0 a 1, se muestra en porcentaje
        configParam(PARAM_ATENUACION_A, 0.f, 1.f, 1.f, "atenuacion a", "%", 0.f, 100.f);
        configParam(PARAM_ATENUACION_B, 0.f, 1.f, 1.f, "atenuacion b", "%", 0.f, 100.f);

        configInput(ENTRADA_A, "a");
        configInput(ENTRADA_B, "b");

        configOutput(SALIDA_A, "a atenuada");
        configOutput(SALIDA_B, "b atenuada");

        // con el modulo desactivado la senal pasa sin atenuar
        configBypass(ENTRADA_A, SALIDA_A);
        configBypass(ENTRADA_B, SALIDA_B);
    }

    // atenua una entrada monofonica
    // sin cable, getVoltage() es 0V, y la salida queda en 0V
    void atenuar(int entrada, int salida, int perilla)
    {
        float ganancia = params[perilla].getValue();

        outputs[salida].setVoltage(inputs[entrada].getVoltage() * ganancia);
    }

    void process(const ProcessArgs &args) override
    {
        atenuar(ENTRADA_A, SALIDA_A, PARAM_ATENUACION_A);
        atenuar(ENTRADA_B, SALIDA_B, PARAM_ATENUACION_B);
    }
};

namespace layout
{
    // alturas copiadas del panel fisico de atenu v0.1 rev-b
    // (panel/atenu-v-0-rev-b/atenu_panel.scad): placa de 90 mm
    // centrada en el panel, convertida a porcentajes de la altura
    // canal a en la columna izquierda, canal b en la derecha mas abajo,
    // cada uno de arriba hacia abajo: entrada, perilla, salida
    constexpr float PORCENTAJE_COLUMNA_IZQ = columnas::DOS_1;
    constexpr float PORCENTAJE_COLUMNA_DER = columnas::DOS_2;

    // canal a
    constexpr float PORCENTAJE_ENTRADA_A_X = PORCENTAJE_COLUMNA_IZQ;
    constexpr float PORCENTAJE_ENTRADA_A_Y = 0.235f;
    constexpr float PORCENTAJE_PERILLA_A_X = PORCENTAJE_COLUMNA_IZQ;
    constexpr float PORCENTAJE_PERILLA_A_Y = 0.403f;
    constexpr float PORCENTAJE_SALIDA_A_X = PORCENTAJE_COLUMNA_IZQ;
    constexpr float PORCENTAJE_SALIDA_A_Y = 0.710f;

    // canal b
    constexpr float PORCENTAJE_ENTRADA_B_X = PORCENTAJE_COLUMNA_DER;
    constexpr float PORCENTAJE_ENTRADA_B_Y = 0.290f;
    constexpr float PORCENTAJE_PERILLA_B_X = PORCENTAJE_COLUMNA_DER;
    constexpr float PORCENTAJE_PERILLA_B_Y = 0.535f;
    constexpr float PORCENTAJE_SALIDA_B_X = PORCENTAJE_COLUMNA_DER;
    constexpr float PORCENTAJE_SALIDA_B_Y = 0.780f;
}

// widget
struct AtenuModuloWidget : ModuleWidget
{
    AtenuModuloWidget(AtenuModulo *modulo)
    {
        setModule(modulo);
        setPanel(APP->window->loadSvg(asset::plugin(pluginInstance, "res/AtenuModulo.svg")));

        // tornillos, como el panel fisico: solo a la izquierda
        agregarTornillos(this, true);

        Posicionador posicionador(dimensiones::ATENU_ANCHO, dimensiones::ATENU_ALTURA);

        // canal a
        addInput(createInputCentered<PJ301MPort>(
            posicionador.posicion(layout::PORCENTAJE_ENTRADA_A_X, layout::PORCENTAJE_ENTRADA_A_Y),
            modulo, AtenuModulo::ENTRADA_A));

        addParam(createParamCentered<RoundBlackKnob>(
            posicionador.posicion(layout::PORCENTAJE_PERILLA_A_X, layout::PORCENTAJE_PERILLA_A_Y),
            modulo, AtenuModulo::PARAM_ATENUACION_A));

        addOutput(createOutputCentered<PJ301MPort>(
            posicionador.posicion(layout::PORCENTAJE_SALIDA_A_X, layout::PORCENTAJE_SALIDA_A_Y),
            modulo, AtenuModulo::SALIDA_A));

        // canal b
        addInput(createInputCentered<PJ301MPort>(
            posicionador.posicion(layout::PORCENTAJE_ENTRADA_B_X, layout::PORCENTAJE_ENTRADA_B_Y),
            modulo, AtenuModulo::ENTRADA_B));

        addParam(createParamCentered<RoundBlackKnob>(
            posicionador.posicion(layout::PORCENTAJE_PERILLA_B_X, layout::PORCENTAJE_PERILLA_B_Y),
            modulo, AtenuModulo::PARAM_ATENUACION_B));

        addOutput(createOutputCentered<PJ301MPort>(
            posicionador.posicion(layout::PORCENTAJE_SALIDA_B_X, layout::PORCENTAJE_SALIDA_B_Y),
            modulo, AtenuModulo::SALIDA_B));
    }
};

Model *modeloAtenu = createModel<AtenuModulo, AtenuModuloWidget>("atenu");
