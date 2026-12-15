# GANGS CLIPPER

Soft clipper mono y estéreo de **GANGS AUDIO**. GitHub Actions descarga JUCE 8.0.18-security y genera el instalador universal para macOS (Intel y Apple Silicon) y el VST3 para Windows x64. Puedes crear el repositorio, compilar y descargar desde el navegador.

## 1. Crea el repositorio

1. Inicia sesión en GitHub y abre [New repository](https://github.com/new).
2. En **Owner** selecciona tu cuenta y en **Repository name** escribe `gangs-clipper`.
3. Elige **Private** si solo vas a usarlo tú. Activa **Add README** para crear la primera rama y pulsa **Create repository**. La guía usa `main`. Si tu cuenta creó la rama con otro nombre, ajusta la lista `branches` de `build.yml` al nombre que ves en GitHub. [Cómo crear un repositorio](https://docs.github.com/en/repositories/creating-and-managing-repositories/creating-a-new-repository)

## 2. Copia los archivos

Descomprime `GANGS_CLIPPER_Repositorio.zip` o abre la carpeta de fuentes `GANGS CLIPPER`. Usa los archivos dentro de esa carpeta como contenido de la raíz del repositorio.

1. En la pestaña **Code**, vuelve a la raíz del repositorio. Pulsa **Add file → Create new file**. Si tu ventana es angosta, el botón puede verse como **+**.
2. En **Name your file…**, escribe una de las rutas de la tabla tal como aparece, incluidas las mayúsculas y las barras `/`. GitHub crea las carpetas de la ruta.
3. Abre en un editor de texto el archivo local con la misma ruta. Copia todo su contenido, pégalo en el editor de GitHub y pulsa **Commit changes…**. En el diálogo, elige **Commit directly to the `main` branch** y confirma con **Commit changes**.
4. Repite con cada fila. Para el `README.md` que ya existe, ábrelo en GitHub, pulsa el lápiz **Edit this file** y reemplaza su contenido. Guarda `.github/workflows/build.yml` al final para que la primera compilación encuentre todos los archivos. [Cómo crear archivos desde GitHub](https://docs.github.com/en/repositories/working-with-files/managing-files/creating-new-files)

| Ruta en GitHub | Contenido |
| --- | --- |
| `CMakeLists.txt` | Descarga de JUCE y configuración de compilación |
| `Source/SoftClipCurve.h` | Curva y conversión del Threshold |
| `Source/PluginProcessor.h` | Declaración del procesador |
| `Source/PluginProcessor.cpp` | DSP, parámetros y guardado de estado |
| `Source/PluginEditor.h` | Declaración del editor |
| `Source/PluginEditor.cpp` | Perillas, botón 4x y visualizador de audio |
| `Assets/*.png` | Panel, perillas, logo y tipografía rasterizada. Conserva los nombres de los archivos del ZIP. |
| `Tests/CurveChecks.cpp` | Pruebas numéricas de la curva |
| `README.md` | Esta guía |
| `.github/workflows/build.yml` | Compilación y empaquetado en GitHub Actions |

## 3. Descarga el instalador

1. Abre la pestaña **Actions**. Si GitHub te muestra un botón para habilitar los flujos, actívalos.
2. En la barra izquierda, pulsa **Build GANGS CLIPPER**. Se inicia una ejecución cuando guardas el workflow en `main`. También puedes lanzarla con **Run workflow → main → Run workflow**. [Ejecución manual desde el navegador](https://docs.github.com/en/actions/how-tos/manage-workflow-runs/manually-run-a-workflow)
3. Abre la ejecución más reciente. Cuando los dos trabajos estén en verde, baja a **Artifacts**.
4. En Mac, pulsa **GANGS_CLIPPER_Installer.pkg**. En Windows, pulsa **GANGS_CLIPPER_Windows.zip**. Inicia sesión con una cuenta que pueda leer el repositorio para descargar. [Descarga de artefactos](https://docs.github.com/en/actions/how-tos/manage-workflow-runs/download-workflow-artifacts)

Si un trabajo aparece en rojo, ábrelo en esa misma ejecución y expande el primer paso que falló para ver el error. Después de corregir el archivo indicado, el siguiente commit en `main` lanza otra ejecución.

## 4. Instala y escanea

**macOS 11 o posterior.** Cierra el DAW, abre `GANGS_CLIPPER_Installer.pkg` y sigue el asistente con una cuenta de administrador. El paquete instala `GANGS CLIPPER.vst3` en `/Library/Audio/Plug-Ins/VST3` y `GANGS CLIPPER.component` en `/Library/Audio/Plug-Ins/Components`. El flujo aplica firma ad hoc a los plugins. El `.pkg` se genera sin certificado Developer ID y sin notarización. Si macOS bloquea tu propia descarga de GitHub, usa **Ajustes del Sistema → Privacidad y seguridad → Abrir igualmente**, si el sistema ofrece esa opción. [Avisos de macOS](https://support.apple.com/en-us/102445) · [Notarización de Apple](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution/)

**Windows x64.** Cierra el DAW, haz clic derecho sobre `GANGS_CLIPPER_Windows.zip` y elige **Extraer todo**. Copia la carpeta completa `GANGS CLIPPER.vst3`, incluido su directorio `Contents`, a `C:\Program Files\Common Files\VST3`. Windows puede pedir permisos de administrador. [Ubicación VST3 en Windows](https://helpcenter.steinberg.de/hc/en-us/articles/115000177084-VST-plug-in-locations-on-Windows)

Vuelve a abrir tu DAW y escanea los plugins. En FL Studio ve a **Options → Manage plugins**, activa **Verify plugins** y pulsa **Find more plugins**. Busca **GANGS CLIPPER** entre los efectos del mezclador. [Gestor de plugins de FL Studio](https://www.image-line.com/fl-studio-learning-content/fl-studio-online-manual/html/basics_externalplugins.htm)

## Controles y curva de referencia

| Control | Rango | Valor inicial |
| --- | --- | --- |
| **Threshold** | −20 a 0 dB | −2,14 dB |
| **Post Gain** | −12 a +12 dB, aplicado a la señal procesada | 0 dB |
| **Mix** | 0 % dry a 100 % wet, mezcla lineal en los parámetros del DAW | 100 % |
| **Oversampling 4x** | Activa el procesamiento del recorte a 4× | Desactivado |

La interfaz muestra **Threshold**, **Post Gain** y el interruptor **4x**. La galaxia toma la señal de salida y suma la energía de ambos canales por banda. Los graves expanden la nube, los medios dan volumen a los brazos y los agudos iluminan los destellos. El título es un gráfico trazado con Moderniz. Las etiquetas usan una condensada libre de estilo similar al Impact de la maqueta. [Moderniz, nota del autor](https://www.dafont.com/moderniz.font) · [Impact, nota del autor](https://www.dafont.com/impact.font)

Con **4x desactivado**, la curva pasa las muestras por debajo del umbral sin modificar su amplitud y reduce los picos por encima con una rodilla exponencial y un techo previo a Post Gain de 0 dBFS. El umbral se aproxima al paso más cercano de `1/128`, con un máximo de `127/128`. La fórmula y los pasos siguen mediciones públicas de Fruity Soft Clipper. La equivalencia muestra a muestra con una versión concreta de FL Studio queda pendiente de verificar con sus propios renders. [Manual de Image-Line](https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/plugins/Fruity%20Soft%20Clipper.htm) · [Medición publicada](https://gearspace.com/threads/measured-the-fruity-soft-clipper-its-a-closed-form-waveshaper-and-its-aliasing-is-worse-than-i-expected.1468361/)

El plugin procesa cada canal por separado con la misma curva y los mismos filtros. El modo 4x emplea FIR y filtra la corrección no lineal. El procesador mantiene ambas rutas en marcha para cambiar de modo con un fundido breve y reporta la misma latencia al DAW en ambos modos. **Post Gain** puede llevar la salida por encima de 0 dBFS. [Oversampling en JUCE](https://docs.juce.com/master/classjuce_1_1dsp_1_1Oversampling.html)

Para comprobar la equivalencia en FL Studio, renderiza el mismo sweep o bucle de batería a WAV de 32 bits flotantes con cada clipper como único efecto. Empieza con ambos Threshold de fábrica, Post en ganancia unitaria y GANGS CLIPPER al 100 % de Mix con 4x apagado. Usa idénticos niveles, frecuencia de muestreo y punto de inicio. Alinea ambos renders a la muestra, invierte la polaridad de uno, suma y mide el pico del residual. Repite con otros niveles de entrada y valores de Threshold equivalentes. [Opciones de exportación de FL Studio](https://www.image-line.com/fl-studio-learning-content/fl-studio-online-manual/html/fformats_save_export.htm)
