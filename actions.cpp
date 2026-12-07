#include "actions.hpp"


sf::Vector2f move(float panSpeed, sf::Time dt) {
	sf::Vector2f movement(0.f, 0.f);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W))
        movement.y -= panSpeed * dt.asSeconds();
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S))
        movement.y += panSpeed * dt.asSeconds();
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A))
        movement.x -= panSpeed * dt.asSeconds();
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D))
        movement.x += panSpeed * dt.asSeconds();

    return movement;
}

sf::Vector2f getCenter(sf::View view, sf::Vector2f imgSize) {
    sf::Vector2f center = view.getCenter();
    sf::Vector2f viewSize = view.getSize();
    sf::Vector2f halfSize = viewSize / 2.f;

    // Clamp X axis
    if (viewSize.x <= imgSize.x) {
        center.x = std::clamp(center.x, halfSize.x, imgSize.x - halfSize.x);
    }
    else {
        center.x = imgSize.x / 2.f; // Center if window is wider than image
    }

    // Clamp Y axis
    if (viewSize.y <= imgSize.y) {
        center.y = std::clamp(center.y, halfSize.y, imgSize.y - halfSize.y);
    }
    else {
        center.y = imgSize.y / 2.f; // Center if window is taller than image
    }

    return center;
}

sf::Vector2i setOrigin(const sf::RenderWindow& window) {
    sf::Vector2f worldPos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
    return sf::Vector2i{ static_cast<int>(worldPos.x), static_cast<int>(worldPos.y) };
}

sf::Vector2i setTemporaryOrigin(const sf::RenderWindow& window) {
    sf::Vector2f worldPos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
    return sf::Vector2i{ static_cast<int>(worldPos.x), static_cast<int>(worldPos.y) };
}

void fills(sf::Vector2i startPos, const sf::Image& img, std::vector<sf::Vector2i>& temporaryDefect) {
    sf::Vector2u imgSize = img.getSize();

    // 1. Bounds check
    if (startPos.x < 0 || startPos.x >= static_cast<int>(imgSize.x) ||
        startPos.y < 0 || startPos.y >= static_cast<int>(imgSize.y)) {
        return;
    }

    // 2. Create a 2D visited grid to track pixels
    std::vector<std::vector<bool>> visited(imgSize.y, std::vector<bool>(imgSize.x, false));

    // Mark existing defects as visited so we don't re-add them
    for (const auto& p : temporaryDefect) {
        if (p.x >= 0 && p.x < static_cast<int>(imgSize.x) &&
            p.y >= 0 && p.y < static_cast<int>(imgSize.y)) {
            visited[p.y][p.x] = true;
        }
    }

    // If the clicked pixel is already visited/red, do nothing
    if (visited[startPos.y][startPos.x]) {
        return;
    }

    // 3. BFS Queue for flood filling
    std::queue<sf::Vector2i> q;
    q.push(startPos);
    visited[startPos.y][startPos.x] = true;

    // 4-way directional offsets (Up, Down, Left, Right)
    const int dx[] = { 0, 0, -1, 1 };
    const int dy[] = { -1, 1, 0, 0 };

    while (!q.empty()) {
        sf::Vector2i curr = q.front();
        q.pop();

        // Directly modify/add to temporaryDefect passed by reference
        temporaryDefect.push_back(curr);

        // Check the 4 neighbors
        for (int i = 0; i < 4; ++i) {
            int nx = curr.x + dx[i];
            int ny = curr.y + dy[i];

            // Check bounds and whether neighbor has not been visited
            if (nx >= 0 && nx < static_cast<int>(imgSize.x) &&
                ny >= 0 && ny < static_cast<int>(imgSize.y)) {
                if (!visited[ny][nx]) {
                    visited[ny][nx] = true;
                    q.push({ nx, ny });
                }
            }
        }
    }
}

void saveSheetBinary(const std::vector<sf::Vector2i>& sheet, const std::string& filePath) {
    std::ofstream out(filePath, std::ios::binary);
    if (!out) {
        std::cerr << "Error: Could not open " << filePath << " for writing.\n";
        return;
    }
    size_t count = sheet.size();
    out.write(reinterpret_cast<const char*>(&count), sizeof(count));
    if (count > 0) {
        out.write(reinterpret_cast<const char*>(sheet.data()), count * sizeof(sf::Vector2i));
    }
    std::cout << "Saved " << count << " defects to " << filePath << "\n";
}

std::vector<sf::Vector2i> loadSheetBinary(const std::string& filePath) {
    std::vector<sf::Vector2i> loaded;
    std::ifstream in(filePath, std::ios::binary);
    if (!in) {
        std::cerr << "Error: Could not open " << filePath << " for reading.\n";
        return loaded;
    }
    size_t count = 0;
    in.read(reinterpret_cast<char*>(&count), sizeof(count));
    loaded.resize(count);
    if (count > 0) {
        in.read(reinterpret_cast<char*>(loaded.data()), count * sizeof(sf::Vector2i));
    }
    return loaded;
}

void buildViewerGeometry(const std::vector<sf::Vector2i>& points, sf::VertexArray& outScreenPoints, sf::VertexArray& outWorldSquares) {
    outScreenPoints.setPrimitiveType(sf::PrimitiveType::Points);
    outScreenPoints.resize(points.size());

    outWorldSquares.setPrimitiveType(sf::PrimitiveType::Triangles);
    outWorldSquares.resize(points.size() * 6);

    for (size_t i = 0; i < points.size(); ++i) {
        float x = static_cast<float>(points[i].x);
        float y = static_cast<float>(points[i].y);

        // 1. Always-visible 1px black dot when zoomed out
        outScreenPoints[i] = { { x + 0.5f, y + 0.5f }, sf::Color::Black };

        // 2. Exact 1x1 black square when zoomed in close
        size_t idx = i * 6;
        outWorldSquares[idx + 0] = { { x, y }, sf::Color::Black };
        outWorldSquares[idx + 1] = { { x + 1.f, y }, sf::Color::Black };
        outWorldSquares[idx + 2] = { { x + 1.f, y + 1.f }, sf::Color::Black };
        outWorldSquares[idx + 3] = { { x, y }, sf::Color::Black };
        outWorldSquares[idx + 4] = { { x + 1.f, y + 1.f }, sf::Color::Black };
        outWorldSquares[idx + 5] = { { x, y + 1.f }, sf::Color::Black };
    }
}

sf::RectangleShape buildBoundingBox(const std::vector<sf::Vector2i>& points, sf::Vector2i V) {
    float minX = 0.f;
    float maxX = static_cast<float>(std::max(0, V.x));
    float minY = 0.f;
    float maxY = static_cast<float>(std::max(0, V.y));

    for (const auto& pt : points) {
        if (pt.x < minX) minX = static_cast<float>(pt.x);
        if (pt.x > maxX) maxX = static_cast<float>(pt.x);
        if (pt.y < minY) minY = static_cast<float>(pt.y);
        if (pt.y > maxY) maxY = static_cast<float>(pt.y);
    }

    // Add 200px margin around the area
    float left = minX - 200.f;
    float top = minY - 200.f;
    float width = (maxX - minX) + 400.f; // 200px left + 200px right
    float height = (maxY - minY) + 400.f; // 200px top + 200px bottom

    sf::RectangleShape box({ width, height });
    box.setPosition({ left, top });
    box.setFillColor(sf::Color::Transparent);
    box.setOutlineColor(sf::Color::Blue);
    box.setOutlineThickness(-2.f); // Negative thickness keeps outline crisp inside bounds
    return box;
}

// Build true-scale 1x1 world-unit black squares for all defects
sf::VertexArray buildTrueScaleSquares(const std::vector<sf::Vector2i>& points) {
    sf::VertexArray squares(sf::PrimitiveType::Triangles, points.size() * 6);
    for (size_t i = 0; i < points.size(); ++i) {
        float x = static_cast<float>(points[i].x);
        float y = static_cast<float>(points[i].y);
        size_t idx = i * 6;

        squares[idx + 0] = { { x, y }, sf::Color::Black };
        squares[idx + 1] = { { x + 1.f, y }, sf::Color::Black };
        squares[idx + 2] = { { x + 1.f, y + 1.f }, sf::Color::Black };
        squares[idx + 3] = { { x, y }, sf::Color::Black };
        squares[idx + 4] = { { x + 1.f, y + 1.f }, sf::Color::Black };
        squares[idx + 5] = { { x, y + 1.f }, sf::Color::Black };
    }
    return squares;
}

