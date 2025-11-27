#include <algorithm>  // std::max
#include <cmath>      // std::abs, std::sqrt
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

// Estructura para representar un píxel
struct Pixel {
  int r, g, b;
};

// Estructura para representar una imagen
struct Image {
  int width;
  int height;
  std::vector<Pixel> pixels;
};

/**
 * @brief Carga una imagen PPM (Formato P3 - ASCII).
 *
 * Devuelve un objeto Image vacío (width=0) en caso de fallo,
 * imprimiendo el error en std::cerr.
 */
Image load_ppm(std::string const & filename) {
  std::ifstream file(filename);
  if (!file.is_open()) {
    std::cerr << "Error: No se pudo abrir el archivo: " << filename << "\n";
    return {0, 0, {}};
  }

  std::string format;
  if (!(file >> format) || format != "P3") {
    std::cerr << "Error de formato: se requiere 'P3' en el archivo " << filename << "\n";
    return {0, 0, {}};
  }

  int width, height, max_val;
  if (!(file >> width >> height >> max_val)) {
    std::cerr << "Error de lectura: no se pudieron obtener las dimensiones o max_val en "
              << filename << "\n";
    return {0, 0, {}};
  }

  if (max_val != 255) {
    std::cerr << "Advertencia: max_val es " << max_val << ". Se asume 255 para comparación.\n";
  }

  Image img;
  img.width  = width;
  img.height = height;
  img.pixels.reserve(width * height);

  for (int i = 0; i < width * height; ++i) {
    int r, g, b;
    if (!(file >> r >> g >> b)) {
      std::cerr << "Error de lectura: datos de píxel incompletos en el archivo " << filename
                << "\n";
      return {0, 0, {}};
    }
    img.pixels.push_back({r, g, b});
  }

  return img;
}

int main(int argc, char * argv[]) {
  // Definición de los umbrales de comparación:
  double const MAX_DIFF_THRESHOLD = 150.0;
  double const RMSE_THRESHOLD     = 10.0;

  // 1. Validar argumentos
  if (argc != 3) {
    std::cerr << "Uso: " << argv[0] << " <imagen1.ppm> <imagen2.ppm>\n";
    return 1;
  }

  std::string file1 = argv[1];
  std::string file2 = argv[2];

  // 2. Cargar imágenes
  std::cout << "Cargando " << file1 << "...\n";
  Image img1 = load_ppm(file1);
  if (img1.width == 0) {
    return 1;
  }

  std::cout << "Cargando " << file2 << "...\n";
  Image img2 = load_ppm(file2);
  if (img2.width == 0) {
    return 1;
  }

  // 3. Verificar dimensiones
  if (img1.width != img2.width || img1.height != img2.height) {
    std::cerr << "Error: Las dimensiones de las imágenes no coinciden.\n"
              << file1 << ": " << img1.width << "x" << img1.height << "\n"
              << file2 << ": " << img2.width << "x" << img2.height << "\n";
    return 1;
  }

  size_t num_pixels          = img1.pixels.size();
  double max_diff            = 0.0;
  double sum_squared_diff    = 0.0;
  size_t failing_pixel_count = 0;  // Contador para píxeles que exceden el umbral

  // 4. Calcular diferencias pixel a pixel
  for (size_t i = 0; i < num_pixels; ++i) {
    Pixel const & p1 = img1.pixels[i];
    Pixel const & p2 = img2.pixels[i];

    // Fórmula de la diferencia promedio (por pixel):
    // diff = (abs(r1-r2) + abs(g1-g2) + abs(b1-b2)) / 3
    double diff = (std::abs(p1.r - p2.r) + std::abs(p1.g - p2.g) + std::abs(p1.b - p2.b)) / 3.0;

    // --- Nuevo cálculo: Contar píxeles que fallan ---
    // Un píxel 'falla' si su diferencia supera el umbral global de Max Diff.
    if (diff >= MAX_DIFF_THRESHOLD) {
      failing_pixel_count++;
    }
    // ------------------------------------------------

    // Actualizar Max Diff (Global)
    if (diff > max_diff) {
      max_diff = diff;
    }

    // Para RMSE: sumar el cuadrado de la diferencia
    sum_squared_diff += (diff * diff);
  }

  // 5. Calcular métricas finales
  double rmse = std::sqrt(sum_squared_diff / static_cast<double>(num_pixels));

  double failing_pixel_percent = 0.0;
  if (num_pixels > 0) {
    failing_pixel_percent = (static_cast<double>(failing_pixel_count) / num_pixels) * 100.0;
  }

  // 6. Mostrar resultados y veredicto
  std::cout << "========================================\n";
  std::cout << "RESULTADOS DE LA COMPARACIÓN\n";
  std::cout << "========================================\n";

  // Métricas principales (Max Diff y RMSE)
  std::cout << "Max Difference: " << max_diff << " (Límite: < " << MAX_DIFF_THRESHOLD << ")\n";
  std::cout << "RMSE:           " << rmse << " (Límite: < " << RMSE_THRESHOLD << ")\n";

  // Nueva métrica solicitada
  std::cout << "----------------------------------------\n";
  std::cout << "Pixeles con fallo (>=" << MAX_DIFF_THRESHOLD << "): " << failing_pixel_count << "/"
            << num_pixels << "\n";
  std::cout << "Porcentaje Pixeles Fallidos: " << failing_pixel_percent << "%\n";
  std::cout << "----------------------------------------\n";

  bool cond1 = max_diff < MAX_DIFF_THRESHOLD;
  bool cond2 = rmse < RMSE_THRESHOLD;

  if (cond1 && cond2) {
    std::cout << "[ PASS ] Las imágenes son aceptablemente similares.\n";
    return 0;  // Éxito
  } else {
    std::cout << "[ FAIL ] Las imágenes difieren demasiado.\n";
    if (!cond1) {
      std::cout << " -> Falló Max Difference (Global).\n";
    }
    if (!cond2) {
      std::cout << " -> Falló RMSE.\n";
    }
    return 1;  // Error
  }
}
