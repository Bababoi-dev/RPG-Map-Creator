#pragma once

#include "../../common/Message.hpp"

#include <stdexcept>
#include <string>

//--------------------------------------------------------------------------------
// Fonctions utilitaires pour extraire proprement des entiers depuis un JSON.
// Elles acceptent les valeurs numériques et les chaînes convertibles en nombre.
//---------------------------------------------------------------------------------


// Lit une valeur entière associée à une clé JSON.
// Retourne une valeur par défaut si la clé est absente ou invalide.
inline int json_to_int(const nlohmann::json& data, const char* key, int fallback = -1) {
    if (!data.contains(key)) return fallback;

    const auto& value = data.at(key);
    if (value.is_number_integer()) return value.get<int>();
    if (value.is_string()) {
        try {
            return std::stoi(value.get<std::string>());
        } catch (const std::exception&) {
            return fallback;
        }
    }

    return fallback;
}

// Convertit directement une valeur JSON en entier.
// Utilisé lorsque la valeur n’est pas associée à une clé précise.
inline int json_value_to_int(const nlohmann::json& value, int fallback = -1) {
    if (value.is_number_integer()) return value.get<int>();
    if (value.is_string()) {
        try {
            return std::stoi(value.get<std::string>());
        } catch (const std::exception&) {
            return fallback;
        }
    }

    return fallback;
}
