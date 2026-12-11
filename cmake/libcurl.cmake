find_package(CURL REQUIRED)
set(QV2RAY_CURL_LIBRARIES CURL::libcurl)

if(ANDROID)
    find_package(OpenSSL REQUIRED)
    list(APPEND QV2RAY_CURL_LIBRARIES OpenSSL::SSL OpenSSL::Crypto)
endif()
