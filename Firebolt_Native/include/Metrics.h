/*
 * If not stated otherwise in this file or this component's Licenses.txt file the
 * following copyright and licenses apply:
 *
 * Copyright 2026 RDK Management
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
*/

#pragma once

#include "test_framework.h"

#include "firebolt/firebolt.h"

#include <map>
#include <optional>
#include <sstream>
#include <string>

// Metrics module fixture — shared accessor and helpers for the Metrics API tests.
APITEST_FIXTURE(Metrics)
{
protected:
    Firebolt::Metrics::IMetrics& api()
    {
        return Firebolt::IFireboltAccessor::Instance().MetricsInterface();
    }

    // Entity id used by every media / content test.
    static constexpr const char* kEntityId = "metrics-test-entity";

    // Every age policy a metrics event can carry.
    static constexpr Firebolt::AgePolicy kAgePolicies[] = {
        Firebolt::AgePolicy::ADULT,
        Firebolt::AgePolicy::CHILD,
        Firebolt::AgePolicy::TEEN,
    };

    // Every error type Metrics.error() accepts.
    static constexpr Firebolt::Metrics::ErrorType kErrorTypes[] = {
        Firebolt::Metrics::ErrorType::Network,
        Firebolt::Metrics::ErrorType::Media,
        Firebolt::Metrics::ErrorType::Restriction,
        Firebolt::Metrics::ErrorType::Entitlement,
        Firebolt::Metrics::ErrorType::Other,
    };

    static const char* agePolicyName(Firebolt::AgePolicy p)
    {
        switch (p)
        {
        case Firebolt::AgePolicy::ADULT:
            return "ADULT";
        case Firebolt::AgePolicy::CHILD:
            return "CHILD";
        case Firebolt::AgePolicy::TEEN:
            return "TEEN";
        }
        return "UNKNOWN";
    }

    static const char* errorTypeName(Firebolt::Metrics::ErrorType t)
    {
        switch (t)
        {
        case Firebolt::Metrics::ErrorType::Network:
            return "Network";
        case Firebolt::Metrics::ErrorType::Media:
            return "Media";
        case Firebolt::Metrics::ErrorType::Restriction:
            return "Restriction";
        case Firebolt::Metrics::ErrorType::Entitlement:
            return "Entitlement";
        case Firebolt::Metrics::ErrorType::Other:
            return "Other";
        }
        return "UNKNOWN";
    }

    // Error details of a failed Result<T> / Result<void>, for failure messages.
    template <typename R>
    static std::string failText(const R& r)
    {
        std::ostringstream os;
        os << "error=" << static_cast<int>(r.error())
           << " code=" << r.errorInfo().error()
           << " msg='" << r.errorInfo().message() << "'";
        return os.str();
    }
};
