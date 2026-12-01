# Duplify

Duplify encuentra archivos duplicados por contenido y permite revisarlos, exportar los resultados a CSV y consultar los archivos o carpetas omitidos junto con el motivo.

Al iniciar un escaneo se pueden filtrar extensiones y tamaños, excluir carpetas y elegir si se siguen enlaces o se incluyen carpetas ocultas/de sistema. Los enlaces se ignoran de forma predeterminada y, cuando se siguen, se detectan destinos ya visitados para evitar ciclos.

Antes de mover o eliminar archivos, Duplify vuelve a comprobar existencia, tamaño, fecha de modificación y SHA-256; los archivos que hayan cambiado se excluyen y se informan.

## Pruebas automatizadas

Ejecuta `Duplify.exe --self-test` desde una compilación de Windows. El proceso devuelve un código de salida distinto de cero si falla una prueba y escribe el detalle en `%TEMP%\Duplify-self-test.log`. La suite cubre duplicados idénticos, archivos del mismo tamaño con contenido distinto, archivos vacíos, archivos inaccesibles, modificaciones durante el escaneo, filtros, carpetas protegidas, enlaces de carpeta y la revalidación SHA-256 antes del borrado. La prueba de enlaces se marca como omitida si Windows no permite crear enlaces simbólicos en el equipo.
