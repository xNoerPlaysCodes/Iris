#include "spdlog/spdlog.h"
#include <internal/cli_parser.hpp>
#include <string_view>

namespace iris::internal {
    std::vector<cli_argument> parse_cli(i32 argc, char *argv[]) noexcept {
        struct token {
            std::string_view data { nullptr, 0 };
            u32 start = 0;
        };

        std::vector<cli_argument> args;

        token temp;

        for (i32 i = 1; i < argc; ++i) {
            token tok {
                .data = argv[i]
            };

            bool encountered_alnum = false;
            bool is_flag = false;

            for (char c : tok.data) {
                // Set if alnum is seen
                encountered_alnum = encountered_alnum || std::isalnum(c);

                if (!encountered_alnum && (c == '-' || c == '/')) {
                    is_flag = true;
                    ++tok.start;
                }
            }

            if (is_flag) {
                if (temp.data.data() != nullptr) {
                    cli_argument arg;
                    arg.arg = temp.data.data() + temp.start;
                    args.push_back(std::move(arg));
                }
                temp = tok;
            } else {
                cli_argument arg;
                arg.arg = temp.data.data() + temp.start;
                arg.value = tok.data.data() + tok.start;

                args.push_back(std::move(arg));
                temp = {};
                temp.data = { nullptr, 0 };
            }
        }

        if (temp.data.data() != nullptr) {
            cli_argument arg;
            arg.arg = temp.data.data() + temp.start;
            args.push_back(std::move(arg));
        }

        return args;
    }
}
