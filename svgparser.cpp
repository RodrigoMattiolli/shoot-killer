#include "svgparser.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <iostream>

// Helper para remover espaços
static std::string trim(const std::string &s){
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a==std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b-a+1);
}

// Helper Robusto para pegar atributos
static std::string getAttr(const std::string &tag, const std::string &attr) {
    // Busca por "atributo=" para evitar achar 'r' dentro de 'circle'
    std::string searchKey = attr + "=";
    size_t p = tag.find(searchKey);
    
    // Se não achou, tenta achar com espaço antes " atributo=" (caso raro de formatação)
    if (p == std::string::npos) {
        return "";
    }

    // Encontrou a chave (ex: "r="). Agora busca as aspas.
    size_t q1 = tag.find_first_of("\"'", p);
    if (q1 == std::string::npos) return "";
    
    char quote = tag[q1]; // Descobre se é aspas simples ou duplas
    size_t q2 = tag.find(quote, q1+1);
    if (q2 == std::string::npos) return "";
    
    return tag.substr(q1+1, q2-q1-1);
}

static float toFloat(const std::string &s){
    try {
        return std::stof(s);
    } catch(...) { return 0.0f; }
}

bool SvgParser::ParseFile(const std::string &filepath, std::vector<SvgCircle> &out){
    std::ifstream ifs(filepath);
    if (!ifs.is_open()) return false;
    
    std::stringstream buf;
    buf << ifs.rdbuf();
    std::string content = buf.str();
    
    // Transforma tudo em minúsculo para facilitar o parsing
    std::string low = content;
    std::transform(low.begin(), low.end(), low.begin(), ::tolower);

    size_t pos = 0;
    while (true){
        size_t start = low.find("<circle", pos);
        if (start == std::string::npos) break;
        
        size_t end = low.find('>', start);
        if (end == std::string::npos) break;
        
        std::string tag = low.substr(start, end-start+1);
        
        SvgCircle c;
        // Agora a busca é segura
        std::string cxs = getAttr(tag, "cx");
        std::string cys = getAttr(tag, "cy");
        std::string rs  = getAttr(tag, "r");
        std::string fill = getAttr(tag, "fill");
        
        // Se cx ou cy não existirem, assume 0 (comum em SVG otimizado)
        if (cxs.empty()) cxs = "0";
        if (cys.empty()) cys = "0";
        
        c.cx = toFloat(cxs);
        c.cy = toFloat(cys);
        c.r = toFloat(rs);
        c.fill = trim(fill);
        
        // Só adiciona se tiver um raio válido (evita lixo)
        if (c.r > 0) {
            out.push_back(c);
        }
        
        pos = end+1;
    }
    return true;
}