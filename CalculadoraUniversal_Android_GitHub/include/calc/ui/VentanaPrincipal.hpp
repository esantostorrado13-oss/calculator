#pragma once

#include "calc/core/Configuracion.hpp"
#include "calc/core/ModuloBase.hpp"
#include "calc/core/Parser.hpp"

#include &lt;QCheckBox&gt;
#include &lt;QComboBox&gt;
#include &lt;QFutureWatcher&gt;
#include &lt;QGridLayout&gt;
#include &lt;QLabel&gt;
#include &lt;QLineEdit&gt;
#include &lt;QMainWindow&gt;
#include &lt;QPlainTextEdit&gt;
#include &lt;QPushButton&gt;

#include &lt;functional&gt;
#include &lt;memory&gt;
#include &lt;optional&gt;
#include &lt;string&gt;
#include &lt;utility&gt;
#include &lt;vector&gt;

namespace calc {

class VentanaPrincipal : public QMainWindow {
    Q_OBJECT

public:
    explicit VentanaPrincipal(std::optional&lt;int&gt; digitosIniciales = std::nullopt,
                              QWidget* parent = nullptr);

private slots:
    void ejecutarCalculoRapido();
    void ejecutarOperacion();
    void cambiarModulo(int indice);
    void cambiarOperacion(int indice);
    void detenerEspera();
    void finalizarCalculo();
    void pedirDigitos();
    void aplicarOpciones();
    void guardarResultados();
    void copiarTodo();
    void limpiarPantalla();
    void mostrarAyuda();
    void mostrarAcercaDe();

private:
    Configuracion config_;
    Analizador analizador_;
    std::vectorstd::unique\_ptr\&lt;ModuloBase\&gt; modulos_;
    std::vectorhttps://www.google.com/search?q=std::string advertencias_;
    std::vector&lt;Operacion&gt; operacionesActuales_;
    const Operacion* opActual_ = nullptr;

    QLineEdit* editRapido_ = nullptr;
    QPushButton* btnRapido_ = nullptr;
    QComboBox* comboModulo_ = nullptr;
    QComboBox* comboOperacion_ = nullptr;
    QLabel* lblDescripcion_ = nullptr;
    QGridLayout* layoutFormulario_ = nullptr;
    QWidget* contenedorFormulario_ = nullptr;
    QPushButton* btnCalcular_ = nullptr;
    QPushButton* btnRestablecer_ = nullptr;
    QPushButton* btnDetener_ = nullptr;
    QPlainTextEdit* salida_ = nullptr;
    QLabel* lblEstado_ = nullptr;

    QAction* actLatex_ = nullptr;
    QAction* actBonito_ = nullptr;
    QAction* actDividir_ = nullptr;

    std::vector<std::pair<std::string, std::function<std::string()>>> lectoresCampos_;

    struct TareaResultado {
        quint64 token = 0;
        std::string entrada;
        bool exito = false;
        Resultado resultado;
        std::string errorMsg;
        std::string errorSug;
    };
    QFutureWatcher<TareaResultado> watcher_;
    quint64 tokenActual_ = 0;

    void construirMenu();
    void construirInterfaz();
    void bienvenida();
    void lanzarTrabajo(const std::string& entrada, std::function<Resultado()> trabajo);
    void establecerOcupado(bool ocupado);
    void escribirTexto(const QString& texto, const QString& colorHex = "", bool negrita = false);
    void mostrarResultado(const std::string& entrada, const Resultado& res);
    void mostrarError(const std::string& entrada, const std::string& msg, const std::string& sug);
};

}  // namespace calc
