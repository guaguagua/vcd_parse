#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vcd_parse.h"

// ==================== 实现函数 ====================

// 创建VCD文件结构
vcd_file_t* vcd_file_create(void) {
    vcd_file_t *vcd = malloc(sizeof(vcd_file_t));
    if (!vcd) return NULL;
    
    // 初始化头部
    vcd->header.date = sdsempty();
    vcd->header.version = sdsempty();
    vcd->header.comment = sdsempty();
    vcd->header.timescale = sdsempty();
    vcd->header.timescale_unit = sdsempty();
    vcd->header.timescale_num = 1;
    
    // 初始化其他字段
    vcd->root_scope = NULL;
    vcd->all_variables = NULL;
    vcd->variable_count = 0;
    vcd->variable_capacity = VCD_INITIAL_CAPACITY;
    vcd->time_segments = NULL;
    vcd->time_segment_count = 0;
    vcd->time_segment_capacity = VCD_INITIAL_CAPACITY;
    vcd->start_time = 0;
    vcd->end_time = 0;
    vcd->identifier_hash = NULL;
    vcd->name_hash = NULL;
    
    return vcd;
}

// 销毁VCD文件结构
void vcd_file_destroy(vcd_file_t *vcd) {
    if (!vcd) return;
    
    // 清理头部
    sdsfree(vcd->header.date);
    sdsfree(vcd->header.version);
    sdsfree(vcd->header.comment);
    sdsfree(vcd->header.timescale);
    sdsfree(vcd->header.timescale_unit);
    
    // 清理作用域树
    if (vcd->root_scope) {
        vcd_scope_destroy(vcd->root_scope);
    }
    
    // 清理变量数组
    if (vcd->all_variables) {
        for (int i = 0; i < vcd->variable_count; i++) {
            vcd_variable_destroy(vcd->all_variables[i]);
        }
        free(vcd->all_variables);
    }
    
    // 清理时间段
    if (vcd->time_segments) {
        for (int i = 0; i < vcd->time_segment_count; i++) {
            vcd_time_segment_destroy(vcd->time_segments[i]);
        }
        free(vcd->time_segments);
    }
    
    free(vcd);
}

// 创建变量结构
vcd_variable_t* vcd_variable_create(vcd_var_type_t type, int width, 
                                   const char *identifier, const char *name) {
    vcd_variable_t *var = malloc(sizeof(vcd_variable_t));
    if (!var) return NULL;
    
    var->type = type;
    var->width = width;
    var->identifier = sdsnew(identifier);
    var->name = sdsnew(name);
    var->scope_path = sdsempty();
    var->is_vector = (width > 1);
    
    return var;
}

// 销毁变量结构
void vcd_variable_destroy(vcd_variable_t *var) {
    if (!var) return;
    
    sdsfree(var->identifier);
    sdsfree(var->name);
    sdsfree(var->scope_path);
    free(var);
}

// 解析变量类型
vcd_var_type_t vcd_parse_var_type(const char *type_str) {
    if (strcmp(type_str, "wire") == 0) return VCD_VAR_WIRE;
    if (strcmp(type_str, "reg") == 0) return VCD_VAR_REG;
    if (strcmp(type_str, "parameter") == 0) return VCD_VAR_PARAMETER;
    if (strcmp(type_str, "integer") == 0) return VCD_VAR_INTEGER;
    if (strcmp(type_str, "real") == 0) return VCD_VAR_REAL;
    // ... 其他类型
    return VCD_VAR_UNKNOWN;
}

// 打印头部信息
void vcd_print_header(const vcd_header_t *header) {
    printf("=== VCD 文件头部信息 ===\n");
    printf("日期: %s\n", header->date);
    printf("版本: %s\n", header->version);
    printf("注释: %s\n", header->comment);
    printf("时间标度: %s (%lu %s)\n", header->timescale, 
           header->timescale_num, header->timescale_unit);
    printf("\n");
}

// 变量类型转字符串
const char* vcd_var_type_to_string(vcd_var_type_t type) {
    switch (type) {
        case VCD_VAR_WIRE: return "wire";
        case VCD_VAR_REG: return "reg";
        case VCD_VAR_PARAMETER: return "parameter";
        case VCD_VAR_INTEGER: return "integer";
        case VCD_VAR_REAL: return "real";
        case VCD_VAR_SUPPLY0: return "supply0";
        case VCD_VAR_SUPPLY1: return "supply1";
        case VCD_VAR_TRI: return "tri";
        case VCD_VAR_TRIAND: return "triand";
        case VCD_VAR_TRIOR: return "trior";
        case VCD_VAR_TRIREG: return "trireg";
        case VCD_VAR_TRI0: return "tri0";
        case VCD_VAR_TRI1: return "tri1";
        case VCD_VAR_WAND: return "wand";
        case VCD_VAR_WOR: return "wor";
        default: return "unknown";
    }
}

// 创建作用域
vcd_scope_t* vcd_scope_create(const char *name, vcd_scope_type_t type) {
    vcd_scope_t *scope = malloc(sizeof(vcd_scope_t));
    if (!scope) return NULL;
    
    scope->name = sdsnew(name);
    scope->type = type;
    scope->full_path = sdsempty();
    scope->parent = NULL;
    
    scope->children = NULL;
    scope->children_count = 0;
    scope->children_capacity = VCD_INITIAL_CAPACITY;
    
    scope->variables = NULL;
    scope->variable_count = 0;
    scope->variable_capacity = VCD_INITIAL_CAPACITY;
    
    // 分配初始数组
    scope->children = malloc(sizeof(vcd_scope_t*) * scope->children_capacity);
    scope->variables = malloc(sizeof(vcd_variable_t*) * scope->variable_capacity);
    
    if (!scope->children || !scope->variables) {
        if (scope->children) free(scope->children);
        if (scope->variables) free(scope->variables);
        sdsfree(scope->name);
        sdsfree(scope->full_path);
        free(scope);
        return NULL;
    }
    
    return scope;
}

// 向作用域添加子作用域
int vcd_scope_add_child(vcd_scope_t *parent, vcd_scope_t *child) {
    if (!parent || !child) return VCD_ERROR_SCOPE_MISMATCH;
    
    // 检查容量
    if (parent->children_count >= parent->children_capacity) {
        parent->children_capacity *= 2;
        parent->children = realloc(parent->children,
                                 sizeof(vcd_scope_t*) * parent->children_capacity);
        if (!parent->children) return VCD_ERROR_MEMORY_ALLOC;
    }
    
    // 设置父子关系
    parent->children[parent->children_count++] = child;
    child->parent = parent;
    
    // 更新完整路径
    if (sdslen(parent->full_path) > 0) {
        child->full_path = sdscatprintf(child->full_path, "%s.%s", 
                                       parent->full_path, child->name);
    } else {
        child->full_path = sdscat(child->full_path, child->name);
    }
    
    return VCD_SUCCESS;
}

// 向VCD文件添加变量
int vcd_file_add_variable(vcd_file_t *vcd, vcd_variable_t *var) {
    if (!vcd || !var) return VCD_ERROR_INVALID_VARIABLE;
    
    // 检查容量
    if (vcd->variable_count >= vcd->variable_capacity) {
        vcd->variable_capacity *= 2;
        vcd->all_variables = realloc(vcd->all_variables, 
                                   sizeof(vcd_variable_t*) * vcd->variable_capacity);
        if (!vcd->all_variables) return VCD_ERROR_MEMORY_ALLOC;
    }
    
    vcd->all_variables[vcd->variable_count++] = var;
    return VCD_SUCCESS;
}

// 创建时间段
vcd_time_segment_t* vcd_time_segment_create(uint64_t timestamp) {
    vcd_time_segment_t *segment = malloc(sizeof(vcd_time_segment_t));
    if (!segment) return NULL;
    
    segment->timestamp = timestamp;
    segment->changes = NULL;
    segment->change_count = 0;
    segment->change_capacity = VCD_INITIAL_CAPACITY;
    
    segment->changes = malloc(sizeof(vcd_value_change_t*) * segment->change_capacity);
    if (!segment->changes) {
        free(segment);
        return NULL;
    }
    
    return segment;
}

// 创建值变化记录
vcd_value_change_t* vcd_value_change_create(const char *identifier, const char *value) {
    vcd_value_change_t *change = malloc(sizeof(vcd_value_change_t));
    if (!change) return NULL;
    
    change->identifier = sdsnew(identifier);
    change->value = sdsnew(value);
    change->var = NULL; // 后续通过查找填充
    
    return change;
}

// 向时间段添加值变化
int vcd_time_segment_add_change(vcd_time_segment_t *segment, vcd_value_change_t *change) {
    if (!segment || !change) return VCD_ERROR_INVALID_VALUE;
    
    // 检查容量
    if (segment->change_count >= segment->change_capacity) {
        segment->change_capacity *= 2;
        segment->changes = realloc(segment->changes,
                                 sizeof(vcd_value_change_t*) * segment->change_capacity);
        if (!segment->changes) return VCD_ERROR_MEMORY_ALLOC;
    }
    
    segment->changes[segment->change_count++] = change;
    return VCD_SUCCESS;
}

// 打印头部信息
void vcd_print_header(const vcd_header_t *header) {
    printf("=== VCD 文件头部信息 ===\n");
    if (sdslen(header->date) > 0) {
        printf("日期: %s\n", header->date);
    }
    if (sdslen(header->version) > 0) {
        printf("版本: %s\n", header->version);
    }
    if (sdslen(header->comment) > 0) {
        printf("注释: %s\n", header->comment);
    }
    if (sdslen(header->timescale) > 0) {
        printf("时间标度: %s (%lu %s)\n", header->timescale,
               header->timescale_num, header->timescale_unit);
    }
    printf("\n");
}

// 打印作用域树
void vcd_print_scope_tree(const vcd_scope_t *scope, int indent) {
    if (!scope) return;
    
    // 打印缩进
    for (int i = 0; i < indent; i++) {
        printf("  ");
    }
    
    printf("scope: %s (路径: %s)\n", scope->name, scope->full_path);
    
    // 打印变量
    for (int i = 0; i < scope->variable_count; i++) {
        vcd_variable_t *var = scope->variables[i];
        for (int j = 0; j < indent + 1; j++) {
            printf("  ");
        }
        printf("var: %s %s[%d] %s (%s)\n", 
               vcd_var_type_to_string(var->type),
               var->name, var->width, var->identifier,
               var->is_vector ? "向量" : "标量");
    }
    
    // 递归打印子作用域
    for (int i = 0; i < scope->children_count; i++) {
        vcd_print_scope_tree(scope->children[i], indent + 1);
    }
}

// 打印统计信息
void vcd_print_statistics(const vcd_file_t *vcd) {
    if (!vcd) return;
    
    printf("=== VCD 文件统计信息 ===\n");
    printf("总变量数: %d\n", vcd->variable_count);
    printf("时间段数: %d\n", vcd->time_segment_count);
    printf("时间范围: %lu - %lu\n", vcd->start_time, vcd->end_time);
    printf("仿真时长: %lu 时间单位\n", vcd->end_time - vcd->start_time);
    
    // 统计各种变量类型
    int wire_count = 0, reg_count = 0, other_count = 0;
    for (int i = 0; i < vcd->variable_count; i++) {
        switch (vcd->all_variables[i]->type) {
            case VCD_VAR_WIRE: wire_count++; break;
            case VCD_VAR_REG: reg_count++; break;
            default: other_count++; break;
        }
    }
    
    printf("变量类型分布:\n");
    printf("  wire: %d\n", wire_count);
    printf("  reg: %d\n", reg_count);
    printf("  其他: %d\n", other_count);
    printf("\n");
}
