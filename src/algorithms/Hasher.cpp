
#include "Hasher.h"

#include <openssl/evp.h>

#include <memory>
#include <stdexcept>
#include <sstream>
#include <iomanip>

static std::string sha1(const std::string& input){

    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int digestLength = 0;

    std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>
        context(EVP_MD_CTX_new(), EVP_MD_CTX_free);

    if(context == nullptr){
        throw std::runtime_error("Failed to create SHA-1 context");
    }

    if(EVP_DigestInit_ex(context.get(), EVP_sha1(), nullptr) != 1){
        throw std::runtime_error("Failed to initialize SHA-1");
    }

    if(EVP_DigestUpdate(context.get(), input.data(), input.size()) != 1){
        throw std::runtime_error("Failed to update SHA-1");
    }

    if(EVP_DigestFinal_ex(context.get(), digest, &digestLength) != 1){
        throw std::runtime_error("Failed to finalize SHA-1");
    }

    std::stringstream result;

    result << std::hex << std::setfill('0');

    for(unsigned int i = 0; i < digestLength; i++){
        result << std::setw(2) << static_cast<unsigned int>(digest[i]);
    }

    return result.str();
}

std::string Hasher::hashBlob(const std::string& content){

    std::string input =
        "blob " + std::to_string(content.size()) + '\0' + content;

    return sha1(input);
}

std::string Hasher::hashCommit(const std::string& content){

    std::string input =
        "commit " + std::to_string(content.size()) + '\0' + content;

    return sha1(input);
}
