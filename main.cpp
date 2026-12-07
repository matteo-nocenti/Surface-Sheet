#include "sfml.hpp"
#include "fileReading.hpp"
#include "actions.hpp"
#include <unordered_set>
#include <vector>
#include <algorithm>
#include <string>

struct Vector2iHash {
    std::size_t operator()(const sf::Vector2i& v) const noexcept {
        std::size_t h1 = std::hash<int>{}(v.x);
        std::size_t h2 = std::hash<int>{}(v.y);
        return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
    }
};

static sf::VertexArray buildColoredPixelOverlay(const std::vector<sf::Vector2i>& points, sf::Color color) {
    sf::VertexArray overlay(sf::PrimitiveType::Triangles, points.size() * 6);
    for (size_t i = 0; i < points.size(); ++i) {
        float x = static_cast<float>(points[i].x);
        float y = static_cast<float>(points[i].y);
        size_t idx = i * 6;

        overlay[idx + 0] = { { x, y }, color };
        overlay[idx + 1] = { { x + 1.f, y }, color };
        overlay[idx + 2] = { { x + 1.f, y + 1.f }, color };
        overlay[idx + 3] = { { x, y }, color };
        overlay[idx + 4] = { { x + 1.f, y + 1.f }, color };
        overlay[idx + 5] = { { x, y + 1.f }, color };
    }
    return overlay;
}

int main() {
    std::string folderPath{ "Picture/" };
    std::string binaryFilePath{ "defects.bin" };

    bool isAddingPixel{ false };
    bool isSheetViewerMode{ false };

    std::vector<sf::Vector2i> temporaryDefect;
    std::vector<sf::Vector2i> sheet;
    std::unordered_set<sf::Vector2i, Vector2iHash> sheetLookup;

    // Load existing points from .bin into sheet on startup if the file exists and has data
    if (fs::exists(binaryFilePath) && fs::file_size(binaryFilePath) > 0) {
        for (const auto& pt : loadSheetBinary(binaryFilePath)) {
            if (sheetLookup.insert(pt).second) {
                sheet.push_back(pt);
            }
        }
        std::cout << "Loaded " << sheet.size() << " existing points from " << binaryFilePath << "\n";
    }

    // Viewer mode geometry & state
    std::vector<sf::Vector2i> loadedPoints;
    sf::VertexArray viewerWorldSquares;

    sf::VertexArray referenceAxes(sf::PrimitiveType::Lines, 4);
    referenceAxes[0] = { { -1000000.f, 0.f }, sf::Color::Red };   // X-axis
    referenceAxes[1] = { { 1000000.f, 0.f }, sf::Color::Red };
    referenceAxes[2] = { { 0.f, -1000000.f }, sf::Color::Blue };  // Y-axis
    referenceAxes[3] = { { 0.f,  1000000.f }, sf::Color::Blue };

    sf::RenderWindow window(sf::VideoMode(sf::Vector2u{ 1200, 800 }), "Working Window", sf::Style::Default);
    std::optional<fs::path> file = getFirstFile(folderPath);
    if (!file) {
        std::cerr << "Error: No files found in " << folderPath << std::endl;
        return -1;
    }

    // Load texture (only the first file in folderPath)
    sf::Texture texture;
    if (!texture.loadFromFile(*file)) {
        std::cerr << "Error: Failed to load image " << *file << std::endl;
        return -1;
    }

    // Create an editable image copy for live pixel drawing updates
    sf::Image img = texture.copyToImage();

    sf::Sprite sprite(texture);
    sf::Vector2f imgSize(texture.getSize());

    sf::View cameraView(sf::FloatRect({ 0.f, 0.f }, { 1200.f, 800.f }));
    cameraView.setCenter({ 600.f, 400.f });

    float panSpeed = 1000.f;
    sf::Clock deltaClock;

    while (window.isOpen()) {
        sf::Time dt = deltaClock.restart();

        while (const std::optional event = window.pollEvent()) {

            // Closing window
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
            // Window resized
            else if (const auto* resized = event->getIf<sf::Event::Resized>()) {
                cameraView.setSize(sf::Vector2f(resized->size));
            }
            // Zoom in-out anchored to mouse cursor
            else if (const auto* wheelScrolled = event->getIf<sf::Event::MouseWheelScrolled>()) {
                sf::Vector2i mousePixel = sf::Mouse::getPosition(window);
                sf::Vector2f beforeZoom = window.mapPixelToCoords(mousePixel, cameraView);

                if (wheelScrolled->delta > 0) {
                    cameraView.zoom(0.75f); // Zoom in
                }
                else if (wheelScrolled->delta < 0) {
                    cameraView.zoom(1.33f); // Zoom out
                }

                sf::Vector2f afterZoom = window.mapPixelToCoords(mousePixel, cameraView);
                cameraView.move(beforeZoom - afterZoom);
            }
            // Mouse clicked (only active in editor mode)
            else if (const auto* mousePressed = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (isSheetViewerMode) continue;

                // Adding pixel (Left Click + LControl)
                if (mousePressed->button == sf::Mouse::Button::Left && sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LControl)) {
                    isAddingPixel = true;
                    sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
                    sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos, cameraView);
                    sf::Vector2i imagePixelPos(static_cast<int>(worldPos.x), static_cast<int>(worldPos.y));
                    std::cout << "PIXEL POSITION: " << imagePixelPos.x << ", " << imagePixelPos.y << "\n";
                    bool isPresent{ false };
                    for (auto [x, y] : temporaryDefect) {
                        if (imagePixelPos.x == x && imagePixelPos.y == y) {
                            isPresent = true;
                        }
                    }
                    if (!isPresent) {
                        temporaryDefect.push_back(imagePixelPos);
                    }
                }
                else if (mousePressed->button == sf::Mouse::Button::Right) {
                    sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
                    sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos, cameraView);
                    sf::Vector2i imagePixelPos(static_cast<int>(worldPos.x), static_cast<int>(worldPos.y));
                    fills(imagePixelPos, img, temporaryDefect);
                }
            }
            else if (const auto* mouseReleased = event->getIf<sf::Event::MouseButtonReleased>()) {
                if (mouseReleased->button == sf::Mouse::Button::Left) {
                    isAddingPixel = false;
                }
            }
            else if (const auto* mouseMoved = event->getIf<sf::Event::MouseMoved>()) {
                if (!isSheetViewerMode && isAddingPixel) {
                    sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
                    sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos, cameraView);
                    sf::Vector2i imagePixelPos(static_cast<int>(worldPos.x), static_cast<int>(worldPos.y));
                    bool isPresent{ false };
                    for (auto [x, y] : temporaryDefect) {
                        if (imagePixelPos.x == x && imagePixelPos.y == y) {
                            isPresent = true;
                        }
                    }
                    if (!isPresent) {
                        std::cout << "PIXEL POSITION: " << imagePixelPos.x << ", " << imagePixelPos.y << "\n";
                        temporaryDefect.push_back(imagePixelPos);
                    }
                }
            }
            // Key pressed
            else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                if (keyPressed->code == sf::Keyboard::Key::C) {
                    std::cout << "\n*=============*\n";
                    std::cout << "CURRENT POINTS\n";
                    for (auto [x, y] : temporaryDefect) {
                        std::cout << x << " " << y << "\n";
                    }
                    std::cout << "*=============*\n\n";
                }
                else if (keyPressed->code == sf::Keyboard::Key::Add && !isSheetViewerMode) {
                    size_t addedCount = 0;
                    for (const auto& point : temporaryDefect) {
                        if (sheetLookup.insert(point).second) {
                            sheet.push_back(point);
                            ++addedCount;
                        }
                    }

                    temporaryDefect.clear();
                    isAddingPixel = false;

                    saveSheetBinary(sheet, binaryFilePath);
                    std::cout << "Added " << addedCount << " new points and overwrote "
                        << binaryFilePath << " (" << sheet.size() << " total points).\n";
                }
                // Toggle Infinite Sheet Viewer on Escape
                else if (keyPressed->code == sf::Keyboard::Key::Escape) {
                    isSheetViewerMode = !isSheetViewerMode;

                    if (isSheetViewerMode) {
                        loadedPoints = loadSheetBinary(binaryFilePath);
                        viewerWorldSquares = buildTrueScaleSquares(loadedPoints);

                        cameraView.setSize({ 1200.f, 800.f });
                        cameraView.setCenter({ 0.f, 0.f });
                    }
                    else {
                        cameraView.setSize({ 1200.f, 800.f });
                        cameraView.setCenter({ 600.f, 400.f });
                    }
                }
            }
        }

        if (isSheetViewerMode) {
            // 1. Zoom-scaled WASD movement
            float dynamicSpeed = cameraView.getSize().y * 0.8f * dt.asSeconds();
            sf::Vector2f offset{ 0.f, 0.f };
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) offset.y -= dynamicSpeed;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) offset.y += dynamicSpeed;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) offset.x -= dynamicSpeed;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) offset.x += dynamicSpeed;
            cameraView.move(offset);

            // 2. White canvas + 2 reference axes
            window.clear(sf::Color::White);
            window.setView(cameraView);
            window.draw(referenceAxes);

            // 3. Overzoom whenever LControl is held; otherwise true 1:1 physical ratio
            bool isOverzoomActive = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LControl);

            if (isOverzoomActive && !loadedPoints.empty()) {
                float worldUnitsPerScreenPixel = cameraView.getSize().y / static_cast<float>(window.getSize().y);
                float dotWorldSize = std::max(1.0f, 6.0f * worldUnitsPerScreenPixel);
                float half = dotWorldSize * 0.5f;

                sf::VertexArray boldDots(sf::PrimitiveType::Triangles, loadedPoints.size() * 6);

                for (size_t i = 0; i < loadedPoints.size(); ++i) {
                    float cx = static_cast<float>(loadedPoints[i].x) + 0.5f;
                    float cy = static_cast<float>(loadedPoints[i].y) + 0.5f;
                    size_t idx = i * 6;

                    boldDots[idx + 0] = { { cx - half, cy - half }, sf::Color::Black };
                    boldDots[idx + 1] = { { cx + half, cy - half }, sf::Color::Black };
                    boldDots[idx + 2] = { { cx + half, cy + half }, sf::Color::Black };
                    boldDots[idx + 3] = { { cx - half, cy - half }, sf::Color::Black };
                    boldDots[idx + 4] = { { cx + half, cy + half }, sf::Color::Black };
                    boldDots[idx + 5] = { { cx - half, cy + half }, sf::Color::Black };
                }
                window.draw(boldDots);
            }
            else {
                window.draw(viewerWorldSquares);
            }
        }
        else {
            cameraView.move(move(panSpeed, dt));
            cameraView.setCenter(getCenter(cameraView, imgSize));

            window.clear(sf::Color::Black);
            window.setView(cameraView);
            window.draw(sprite);

            if (!sheet.empty()) {
                sf::VertexArray sheetOverlay = buildColoredPixelOverlay(sheet, sf::Color(255, 0, 0, 128));
                window.draw(sheetOverlay);
            }

            if (!temporaryDefect.empty()) {
                sf::VertexArray tempOverlay = buildColoredPixelOverlay(temporaryDefect, sf::Color(0, 0, 255, 128));
                window.draw(tempOverlay);
            }
        }

        window.display();
    }

    return 0;
}

