#pragma once
#include <inja/inja.hpp>
#include <nlohmann/json.hpp>
#include <string>

namespace core {

/**
 * View - thin wrapper around an inja::Environment pointed at views/.
 * Templates use {{ var }} for output and {% include "layout/sidebar.html" %}
 * for partials, which is the equivalent of the PHP version's
 * `require_once __DIR__ . '/sidebar.php'`.
 */
class View {
public:
    explicit View(const std::string& viewsDir) : env_(viewsDir + "/") {
        env_.set_trim_blocks(true);
        env_.set_lstrip_blocks(true);
    }

    std::string render(const std::string& templatePath, const nlohmann::json& context) {
        return env_.render_file(templatePath, context);
    }

private:
    inja::Environment env_;
};

} // namespace core
