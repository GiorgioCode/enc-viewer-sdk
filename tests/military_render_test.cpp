// military_render_test.cpp — Verificación visual del catálogo naval y sus recursos GPU.
// Usa EGL en CI y, como ejecutable manual opcional, GLFW en macOS sin EGL.
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#ifdef ENC_MILITARY_TEST_GLFW
#include <GLFW/glfw3.h>
#else
#include "test_support.h"
#include <GL/gl.h>
#endif
#include <algorithm>
#include <enc/enc.h>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
constexpr int width = 1280, height = 800;
using Pixels = std::vector<unsigned char>;
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
void ok(const enc::Status& status) {
    if (!status)
        throw std::runtime_error(status.message);
}
#ifdef ENC_MILITARY_TEST_GLFW
struct Context {
    GLFWwindow* window = nullptr;
    Context() {
        require(glfwInit(), "No se pudo inicializar GLFW.");
        glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
        window = glfwCreateWindow(width, height, "Prueba de simbología naval", nullptr, nullptr);
        require(window, "No se pudo crear el contexto de compatibilidad.");
        glfwMakeContextCurrent(window);
    }
    ~Context() {
        glfwDestroyWindow(window);
        glfwTerminate();
    }
};
#else
using Context = enc_test::Context;
#endif
Pixels capture(enc::Viewer& viewer) {
    ok(viewer.render({0, 0, width, height}));
    glFinish();
    Pixels pixels(width * height * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    require(glGetError() == GL_NO_ERROR, "Error OpenGL al dibujar símbolos militares.");
    return pixels;
}
unsigned pixel(const Pixels& pixels, int x, int y) {
    const auto index = static_cast<std::size_t>((height - 1 - y) * width + x) * 3;
    return (unsigned(pixels[index]) << 16) | (unsigned(pixels[index + 1]) << 8) | pixels[index + 2];
}
unsigned count(const Pixels& pixels, int x, int y, unsigned colour, int radius = 25) {
    unsigned result = 0;
    for (int yy = y - radius; yy <= y + radius; ++yy)
        for (int xx = x - radius; xx <= x + radius; ++xx)
            result += pixel(pixels, xx, yy) == colour;
    return result;
}
Pixels patch(const Pixels& pixels, int x, int y) {
    Pixels result;
    for (int yy = y - 20; yy <= y + 20; ++yy)
        for (int xx = x - 20; xx <= x + 20; ++xx) {
            const auto value = pixel(pixels, xx, yy);
            result.push_back(value >> 16);
            result.push_back(value >> 8);
            result.push_back(value);
        }
    return result;
}
void save(const Pixels& pixels, const std::filesystem::path& path) {
    std::ofstream file(path, std::ios::binary);
    file << "P6\n" << width << ' ' << height << "\n255\n";
    for (int row = height - 1; row >= 0; --row)
        file.write(reinterpret_cast<const char*>(pixels.data() + row * width * 3), width * 3);
    require(bool(file), "No se pudo escribir captura de simbología.");
}
void checkCatalogue(enc::Viewer& viewer, const std::filesystem::path& output) {
    auto settings = viewer.contactSettings();
    settings.showNames = false;
    settings.showPastPositions = false;
    settings.vectorMinutes = 0;
    const unsigned colours[] = {0xFFFF80, 0xFFFF80, 0x80E0FF, 0x80E0FF,
                                0xAAFFAA, 0xFF8080, 0xFF8080};
    for (const auto standard : {enc::ContactSymbology::APP6D, enc::ContactSymbology::MILSTD2525D}) {
        settings.symbology = standard;
        ok(viewer.configureContacts(settings));
        const auto entries = enc::militarySymbolCatalogue(standard);
        require(entries.size() <= 54, "Ampliar la grilla de prueba para el catálogo nuevo.");
        for (int affiliation = 0; affiliation < 7; ++affiliation)
            for (int status = 0; status < 2; ++status) {
                viewer.clearContacts();
                std::vector<enc::Contact> reports;
                for (std::size_t i = 0; i < entries.size(); ++i) {
                    enc::Contact report;
                    report.id = std::to_string(i);
                    report.source = enc::ContactSource::Radar;
                    report.state = enc::ContactState::Activated;
                    report.position =
                        viewer.screenToGeo({90. + (i % 9) * 130, 80. + (i / 9) * 110});
                    report.military =
                        enc::MilitarySymbol{entries[i].domain, entries[i].entityCode,
                                            static_cast<enc::MilitaryAffiliation>(affiliation),
                                            static_cast<enc::MilitaryStatus>(status)};
                    reports.push_back(report);
                }
                ok(viewer.upsertContacts(reports));
                const auto pixels = capture(viewer);
                for (std::size_t i = 0; i < reports.size(); ++i) {
                    const auto& entry = entries[i];
                    const bool civilian = (entry.domain == enc::MilitaryDomain::SeaSurface &&
                                           entry.entityCode.substr(0, 2) == "14") ||
                                          (entry.domain == enc::MilitaryDomain::SeaSubsurface &&
                                           entry.entityCode.substr(0, 2) == "12");
                    const auto expectedColour =
                        civilian && affiliation < 5 ? 0xFFA1FF : colours[affiliation];
                    const auto matches =
                        count(pixels, 90 + int(i % 9) * 130, 80 + int(i / 9) * 110, expectedColour);
                    if (matches <= 12) {
                        save(pixels, output / "failure.ppm");
                        std::cerr << "Entidad " << entries[i].entityCode << " dominio "
                                  << int(entries[i].domain) << " perfil " << int(standard)
                                  << " afiliacion " << affiliation << " estado " << status
                                  << " pixeles " << matches << '\n';
                        throw std::runtime_error(
                            "Un símbolo publicado no conserva su afiliación o anclaje geográfico.");
                    }
                }
                if (affiliation == 3 && status == 0)
                    save(pixels,
                         output / (standard == enc::ContactSymbology::APP6D ? "app6-day.ppm"
                                                                            : "mil2525-day.ppm"));
            }
    }
}
void checkBehaviour(enc::Viewer& viewer, const std::filesystem::path& output) {
    viewer.clearContacts();
    auto settings = viewer.contactSettings();
    settings.symbology = enc::ContactSymbology::APP6D;
    ok(viewer.configureContacts(settings));
    enc::Contact contact;
    contact.id = "friend";
    contact.source = enc::ContactSource::Radar;
    contact.state = enc::ContactState::Activated;
    contact.position = viewer.screenToGeo({640, 400});
    contact.military = enc::MilitarySymbol{enc::MilitaryDomain::SeaSurface, "120204",
                                           enc::MilitaryAffiliation::Friend};
    ok(viewer.upsertContacts({contact}));
    const auto frigate = patch(capture(viewer), 640, 400);
    contact.military->entityCode = "000000";
    ok(viewer.upsertContacts({contact}));
    require(patch(capture(viewer), 640, 400) != frigate, "El icono de fragata no se dibuja.");
    const auto generic = patch(capture(viewer), 640, 400);
    contact.military->entityCode = "999999";
    ok(viewer.upsertContacts({contact}));
    require(patch(capture(viewer), 640, 400) == generic,
            "La entidad desconocida no usa el marco genérico.");
    contact.military->entityCode = "120204";
    contact.dangerous = true;
    ok(viewer.upsertContacts({contact}));
    auto pixels = capture(viewer);
    require(count(pixels, 640, 400, 0x80E0FF) > 100 && count(pixels, 640, 400, 0xFF3030) > 20,
            "La alarma recolorea la identidad amiga o carece de anillo externo.");
    ok(viewer.advanceContacts(.75));
    pixels = capture(viewer);
    require(count(pixels, 640, 400, 0x80E0FF) > 100 && count(pixels, 640, 400, 0xFF3030) == 0,
            "El parpadeo oculta la identidad o no apaga sólo su indicación.");
    ok(viewer.selectContact(contact.id));
    require(!viewer.pickContacts({640, 400}).empty(), "El símbolo no se puede seleccionar.");
    contact.dangerous = false;
    contact.timestampSeconds = viewer.contactTime();
    ok(viewer.upsertContacts({contact}));
    ok(viewer.selectContact(std::nullopt));
    viewer.setTheme(enc::Theme::Night);
    const auto night = capture(viewer);
    require(count(night, 640, 400, 0x80E0FF) > 100, "La noche cambia el color de afiliación.");
    save(night, output / "military-night.ppm");
    ok(viewer.releaseGraphicsResources());
    require(capture(viewer) == night, "No se reconstruye el atlas tras liberar recursos GPU.");
    viewer.setTheme(enc::Theme::Day);
    contact.heading = 250;
    ok(viewer.upsertContacts({contact}));
    const auto heading = patch(capture(viewer), 640, 400);
    contact.heading = 90;
    ok(viewer.upsertContacts({contact}));
    require(patch(capture(viewer), 640, 400) == heading,
            "HDG gira las letras del símbolo militar.");
    settings.symbology = enc::ContactSymbology::Nautical;
    ok(viewer.configureContacts(settings));
    require(patch(capture(viewer), 640, 400) != frigate &&
                !viewer.contact(contact.id)->militarySymbol,
            "No se puede recuperar la presentación náutica.");
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 2, "Indicar carpeta de capturas.");
        const std::filesystem::path output = argv[1];
        std::filesystem::create_directories(output);
        Context context;
        enc::Viewer viewer;
        ok(viewer.resize(width, height));
        enc::Camera camera;
        camera.center = {-140, 0}; // Océano uniforme para no confundir carta y color de símbolo.
        camera.pixelsPerDegree = 100;
        ok(viewer.setCamera(camera));
        checkCatalogue(viewer, output);
        checkBehaviour(viewer, output);
        ok(viewer.releaseGraphicsResources());
        std::cout
            << "PASS: 1428 variantes, identidad, iconos, anclaje, alerta, noche y ciclo GPU.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
