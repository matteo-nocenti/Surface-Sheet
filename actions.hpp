#pragma once

#include "sfml.hpp"
#include <algorithm>
#include <queue>
#include <cmath>
#include <fstream>
#include <limits>
#include <iostream>

sf::Vector2f move(float panSpeed, sf::Time dt);
sf::Vector2f getCenter(sf::View view, sf::Vector2f imgSize);
void fills(sf::Vector2i startPos, const sf::Image& img, std::vector<sf::Vector2i>& temporaryDefect);
void exportSheetToSVG(const std::vector<sf::Vector2i>& sheet, const std::string& filename);
void saveSheetBinary(const std::vector<sf::Vector2i>& sheet, const std::string& filePath);
std::vector<sf::Vector2i> loadSheetBinary(const std::string& filePath);
void buildViewerGeometry(const std::vector<sf::Vector2i>& points, sf::VertexArray& outScreenPoints, sf::VertexArray& outWorldSquares);
sf::RectangleShape buildBoundingBox(const std::vector<sf::Vector2i>& points, sf::Vector2i V);
sf::VertexArray buildTrueScaleSquares(const std::vector<sf::Vector2i>& points);
