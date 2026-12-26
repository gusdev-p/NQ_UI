//
// Created by gustavo on 15/12/2026.
//

#ifndef NQ_APP_NQ_UI_HPP
#define NQ_APP_NQ_UI_HPP

/*
 *  NQ-UI Main Header File.
 *      This header just include all the other headers into little one, and add some definitions for API versions.
 */

#define NQ_UI_VERSION "0.0.1" // version
#define NQ_UI_FRAMEWORK_PRETTY_NAME "NQ-UI" // pretty name ;)
#define NQ_UI_FRAMEWORK_UGLY_NAME "nqui" // ugly name, why not?

#include "nq-api/app/app.hpp"
#include "nq-api/webview/webview.hpp"
#include "nq-api/window/window.hpp"
#include "nq-api/exceptions/webview/webview-exceptions.hpp"
#include "nq-api/utils/uuid.hpp"
#include "nq-api/api/api.hpp"
#include "nq-api/api/return_type/return_types.hpp"
#include "nq-api/system/system.hpp"
#include "nq-api/argument_parser/argument_parser.hpp"

#endif //NQ_APP_NQ_UI_HPP
