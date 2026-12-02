#include "Popusintes.hpp"

// suma: mezcladora de tres entradas
// version virtual de https://github.com/piruetasxyz/suma (v0.1 rev-b)
//
// en la placa cada perilla es un divisor de voltaje (entrada en un
// extremo, GND en el otro) y el cursor entra por 100k a un sumador
// inversor, seguido de un segundo inversor: la salida es la suma sin
// invertir, y recorta cerca de +-10V por los rieles de +-12V del TL072
//
// la curva de las perillas se elige en el menu (click derecho):
// - exp: como la placa, que usa potenciometros A100k (logaritmicos)
// - lin: como potenciometros B100k (lineales)

// modulo
struct SumaModulo : Module
{
    enum ParamIds
    {
        PARAM_VOLUMEN_1,
        PARAM_VOLUMEN_2,
        PARAM_VOLUMEN_3,
        NUM_PARAMS,
    };

    enum InputIds
    {
        ENTRADA_1,
        ENTRADA_2,
        ENTRADA_3,
        NUM_INPUTS,
    };

    enum OutputIds
    {
        SALIDA,
        NUM_OUTPUTS,
    };

    enum LightsIds
    {
        NUM_LIGHTS,
    };

    enum Curva
    {
        CURVA_LIN,
        CURVA_EXP,
    };

    static constexpr int NUM_CANALES = 3;

    // voltaje donde recorta la salida, segun la simulacion de la placa
    static constexpr float RECORTE = 10.f;

    // por defecto exp, como la placa
    int curva = CURVA_EXP;

    SumaModulo()
    {
        config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);

        // giro de la perilla, de 0 a 1, se muestra en porcentaje
        configParam(PARAM_VOLUMEN_1, 0.f, 1.f, 1.f, "volumen 1", "%", 0.f, 100.f);
        configParam(PARAM_VOLUMEN_2, 0.f, 1.f, 1.f, "volumen 2", "%", 0.f, 100.f);
        configParam(PARAM_VOLUMEN_3, 0.f, 1.f, 1.f, "volumen 3", "%", 0.f, 100.f);

        configInput(ENTRADA_1, "1");
        configInput(ENTRADA_2, "2");
        configInput(ENTRADA_3, "3");

        configOutput(SALIDA, "suma");

        // con el modulo desactivado pasa la entrada 1 sin cambios
        configBypass(ENTRADA_1, SALIDA);
    }

    // convierte el giro de la perilla (0 a 1) en la fraccion de la
    // resistencia del potenciometro que queda bajo el cursor
    // exp aproxima un potenciometro A (logaritmico) con un cubo:
    // a medio giro deja pasar 12.5%, cerca del 10-15% de un A100k
    float aplicarCurva(float giro)
    {
        if (curva == CURVA_EXP)
        {
            return giro * giro * giro;
        }

        return giro;
    }

    // ganancia de un canal
    // el cursor ve la resistencia de 100k del sumador, igual a la del
    // potenciometro, asi que la ganancia es un poco menor que la
    // fraccion: en lin, a medio giro da 0.4 y no 0.5, como en la
    // simulacion de la placa. en los extremos da 0 y 1
    float calcularGanancia(float giro)
    {
        float fraccion = aplicarCurva(giro);
        return fraccion / (1.f + fraccion * (1.f - fraccion));
    }

    void process(const ProcessArgs &args) override
    {
        float suma = 0.f;

        // sin cable, getVoltage() es 0V, como el switch a GND del jack
        for (int i = 0; i < NUM_CANALES; i++)
        {
            float ganancia = calcularGanancia(params[PARAM_VOLUMEN_1 + i].getValue());
            suma += inputs[ENTRADA_1 + i].getVoltage() * ganancia;
        }

        outputs[SALIDA].setVoltage(clamp(suma, -RECORTE, RECORTE));
    }

    // guarda la curva en el patch
    json_t *dataToJson() override
    {
        json_t *raiz = json_object();
        json_object_set_new(raiz, "curva", json_integer(curva));
        return raiz;
    }

    void dataFromJson(json_t *raiz) override
    {
        json_t *curvaJ = json_object_get(raiz, "curva");
        if (curvaJ)
        {
            curva = json_integer_value(curvaJ);
        }
    }

    // al inicializar (click derecho > initialize) vuelve a exp
    void onReset() override
    {
        curva = CURVA_EXP;
    }
};

namespace layout
{
    // posiciones copiadas del panel fisico de suma v0.1 rev-b
    // (panel/suma-v-0-rev-b/suma_panel.scad): placa de 25 x 100 mm
    // centrada en el panel, convertida a porcentajes
    // perillas en la columna izquierda, entradas y salida en la derecha,
    // cada entrada un poco mas abajo que su perilla
    constexpr float PORCENTAJE_PERILLAS_X = 0.315f;
    constexpr float PORCENTAJE_JACKS_X = 0.776f;

    constexpr float PORCENTAJE_PERILLA_1_Y = 0.434f;
    constexpr float PORCENTAJE_PERILLA_2_Y = 0.563f;
    constexpr float PORCENTAJE_PERILLA_3_Y = 0.687f;

    constexpr float PORCENTAJE_ENTRADA_1_Y = 0.450f;
    constexpr float PORCENTAJE_ENTRADA_2_Y = 0.574f;
    constexpr float PORCENTAJE_ENTRADA_3_Y = 0.698f;

    constexpr float PORCENTAJE_SALIDA_Y = 0.823f;
}

// widget
struct SumaModuloWidget : ModuleWidget
{
    SumaModuloWidget(SumaModulo *modulo)
    {
        setModule(modulo);
        setPanel(APP->window->loadSvg(asset::plugin(pluginInstance, "res/SumaModulo.svg")));

        // tornillos, como el panel fisico: solo a la izquierda
        agregarTornillos(this, true);

        Posicionador posicionador(dimensiones::SUMA_ANCHO, dimensiones::SUMA_ALTURA);

        const float PERILLAS_Y[SumaModulo::NUM_CANALES] = {
            layout::PORCENTAJE_PERILLA_1_Y,
            layout::PORCENTAJE_PERILLA_2_Y,
            layout::PORCENTAJE_PERILLA_3_Y,
        };

        const float ENTRADAS_Y[SumaModulo::NUM_CANALES] = {
            layout::PORCENTAJE_ENTRADA_1_Y,
            layout::PORCENTAJE_ENTRADA_2_Y,
            layout::PORCENTAJE_ENTRADA_3_Y,
        };

        // perillas y entradas
        for (int i = 0; i < SumaModulo::NUM_CANALES; i++)
        {
            addParam(createParamCentered<RoundBlackKnob>(
                posicionador.posicion(layout::PORCENTAJE_PERILLAS_X, PERILLAS_Y[i]),
                modulo, SumaModulo::PARAM_VOLUMEN_1 + i));

            addInput(createInputCentered<PJ301MPort>(
                posicionador.posicion(layout::PORCENTAJE_JACKS_X, ENTRADAS_Y[i]),
                modulo, SumaModulo::ENTRADA_1 + i));
        }

        // salida
        addOutput(createOutputCentered<PJ301MPort>(
            posicionador.posicion(layout::PORCENTAJE_JACKS_X, layout::PORCENTAJE_SALIDA_Y),
            modulo, SumaModulo::SALIDA));
    }

    // menu de click derecho: curva de las perillas
    void appendContextMenu(Menu *menu) override
    {
        SumaModulo *modulo = getModule<SumaModulo>();

        menu->addChild(new MenuSeparator);
        menu->addChild(createIndexPtrSubmenuItem("curva de las perillas",
                                                 {"lin (B100k)", "exp (A100k, como la placa)"},
                                                 &modulo->curva));
    }
};

Model *modeloSuma = createModel<SumaModulo, SumaModuloWidget>("suma");
