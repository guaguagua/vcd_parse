#ifndef VCD_PARSE_H
#define VCD_PARSE_H

#include <stdint.h>
#include "sds.h"

// ==================== 基础数据类型定义 ====================

// VCD变量类型枚举
typedef enum {
    VCD_VAR_WIRE,       // wire类型信号
    VCD_VAR_REG,        // reg类型信号  
    VCD_VAR_PARAMETER,  // parameter参数
    VCD_VAR_INTEGER,    // integer类型
    VCD_VAR_REAL,       // real浮点类型
    VCD_VAR_SUPPLY0,    // supply0电源信号
    VCD_VAR_SUPPLY1,    // supply1电源信号
    VCD_VAR_TRI,        // tri三态信号
    VCD_VAR_TRIAND,     // triand
    VCD_VAR_TRIOR,      // trior
    VCD_VAR_TRIREG,     // trireg
    VCD_VAR_TRI0,       // tri0
    VCD_VAR_TRI1,       // tri1
    VCD_VAR_WAND,       // wand
    VCD_VAR_WOR,        // wor
    VCD_VAR_UNKNOWN     // 未知类型
} vcd_var_type_t;

// VCD作用域类型枚举
typedef enum {
    VCD_SCOPE_MODULE,   // module模块
    VCD_SCOPE_TASK,     // task任务
    VCD_SCOPE_FUNCTION, // function函数
    VCD_SCOPE_BEGIN,    // begin块
    VCD_SCOPE_FORK,     // fork块
    VCD_SCOPE_UNKNOWN   // 未知类型
} vcd_scope_type_t;

// ==================== 头部信息结构 ====================

typedef struct {
    sds date;                  // $date 日期信息
    sds version;               // $version 版本信息  
    sds comment;               // $comment 注释信息
    sds timescale;             // $timescale 完整时间标度字符串
    uint64_t timescale_num;    // 时间标度数值部分 (如 1, 10, 100)
    sds timescale_unit;        // 时间标度单位 (如 "ns", "ps", "us")
} vcd_header_t;

// ==================== 变量和作用域结构 ====================

// VCD变量定义结构
typedef struct {
    vcd_var_type_t type;    // 变量类型
    int width;              // 位宽 (标量为1，向量为实际位宽)
    sds identifier;         // VCD标识符 (如 "!", "\"", "#")
    sds name;              // 变量名 (如 "clk", "data[7:0]")
    sds scope_path;        // 完整作用域路径 (如 "top.cpu.alu")
    int is_vector;         // 是否为向量 (位宽>1)
} vcd_variable_t;

// VCD作用域结构 (树形结构)
typedef struct vcd_scope {
    sds name;                      // 作用域名称
    vcd_scope_type_t type;         // 作用域类型
    sds full_path;                 // 完整路径名
    struct vcd_scope *parent;      // 父作用域指针
    struct vcd_scope **children;   // 子作用域数组
    int children_count;            // 子作用域数量
    int children_capacity;         // 子作用域数组容量
    vcd_variable_t **variables;    // 该作用域内的变量数组
    int variable_count;            // 变量数量  
    int variable_capacity;         // 变量数组容量
} vcd_scope_t;

// ==================== 值变化数据结构 ====================

// VCD值变化记录
typedef struct {
    sds identifier;         // 变量标识符
    sds value;             // 新值 (标量: "0"/"1"/"x"/"z", 向量: "b10110"/"x101x")
    vcd_variable_t *var;   // 指向对应变量的指针 (便于快速查找)
} vcd_value_change_t;

// VCD时间段 - 同一时间戳的所有变化
typedef struct {
    uint64_t timestamp;             // 时间戳
    vcd_value_change_t **changes;   // 该时间点的变化数组
    int change_count;               // 变化数量
    int change_capacity;            // 变化数组容量
} vcd_time_segment_t;

// ==================== 主文件结构 ====================

// VCD文件完整结构
typedef struct {
    // 头部信息
    vcd_header_t header;
    
    // 层次结构
    vcd_scope_t *root_scope;        // 根作用域
    vcd_variable_t **all_variables; // 所有变量的扁平化数组
    int variable_count;             // 总变量数量
    int variable_capacity;          // 变量数组容量
    
    // 时间序列数据
    vcd_time_segment_t **time_segments; // 时间段数组 (按时间排序)
    int time_segment_count;             // 时间段数量
    int time_segment_capacity;          // 时间段数组容量
    
    // 时间范围
    uint64_t start_time;            // 仿真开始时间
    uint64_t end_time;              // 仿真结束时间
    
    // 查找优化
    void *identifier_hash;          // 标识符到变量的哈希表 (可选)
    void *name_hash;               // 变量名到变量的哈希表 (可选)
} vcd_file_t;

// ==================== 解析器状态结构 ====================

// VCD解析器状态枚举
typedef enum {
    VCD_PARSE_HEADER,       // 解析头部信息阶段
    VCD_PARSE_SCOPE_VAR,    // 解析作用域和变量定义阶段
    VCD_PARSE_ENDDEFINITIONS, // 遇到$enddefinitions
    VCD_PARSE_DUMPVARS,     // 解析初始值阶段
    VCD_PARSE_VALUE_CHANGES, // 解析值变化阶段
    VCD_PARSE_COMPLETE,     // 解析完成
    VCD_PARSE_ERROR         // 解析错误
} vcd_parse_state_t;

// VCD解析器结构
typedef struct {
    // 文件相关
    FILE *file;                     // 文件指针
    sds filename;                   // 文件名
    
    // 解析状态
    vcd_parse_state_t state;        // 当前解析状态
    vcd_file_t *vcd;               // 正在构建的VCD结构
    vcd_scope_t *current_scope;     // 当前解析的作用域
    
    // 行处理
    sds line_buffer;               // 当前行缓冲区
    int line_number;               // 当前行号
    int max_line_length;           // 最大行长度
    
    // 错误处理
    int error_code;                // 错误代码
    sds error_message;             // 详细错误信息
    
    // 统计信息
    int parsed_variables;          // 已解析变量数
    int parsed_time_segments;      // 已解析时间段数
    uint64_t last_timestamp;       // 上一个时间戳 (用于验证时间顺序)
    
    // 性能优化
    int batch_size;                // 批处理大小
    void *temp_hash;               // 临时哈希表
} vcd_parser_t;

// ==================== 错误代码定义 ====================

#define VCD_SUCCESS                 0
#define VCD_ERROR_FILE_NOT_FOUND    -1
#define VCD_ERROR_MEMORY_ALLOC      -2
#define VCD_ERROR_INVALID_FORMAT    -3
#define VCD_ERROR_INVALID_TIMESCALE -4
#define VCD_ERROR_INVALID_VARIABLE  -5
#define VCD_ERROR_INVALID_TIMESTAMP -6
#define VCD_ERROR_INVALID_VALUE     -7
#define VCD_ERROR_SCOPE_MISMATCH    -8
#define VCD_ERROR_UNEXPECTED_EOF    -9
#define VCD_ERROR_LINE_TOO_LONG     -10

// ==================== 宏定义 ====================

#define VCD_MAX_LINE_LENGTH     4096    // 最大行长度
#define VCD_MAX_IDENTIFIER_LEN  256     // 最大标识符长度
#define VCD_MAX_NAME_LEN        1024    // 最大变量名长度
#define VCD_INITIAL_CAPACITY    100     // 初始数组容量

// 判断是否为标量值 (单个字符)
#define VCD_IS_SCALAR_VALUE(val) ((val)[0] != 'b' && (val)[0] != 'B' && strlen(val) == 1)

// 判断是否为向量值 (以'b'或'B'开头)
#define VCD_IS_VECTOR_VALUE(val) ((val)[0] == 'b' || (val)[0] == 'B')

// ==================== 函数声明 ====================

// 头部操作函数
vcd_header_t* vcd_header_create(void);
void vcd_header_destroy(vcd_header_t *header);
int vcd_parse_timescale(vcd_header_t *header, const char *timescale_str);

// 作用域操作函数
vcd_scope_t* vcd_scope_create(const char *name, vcd_scope_type_t type);
void vcd_scope_destroy(vcd_scope_t *scope);
int vcd_scope_add_child(vcd_scope_t *parent, vcd_scope_t *child);
int vcd_scope_add_variable(vcd_scope_t *scope, vcd_variable_t *var);
vcd_scope_t* vcd_scope_find_child(vcd_scope_t *parent, const char *name);

// 变量操作函数
vcd_variable_t* vcd_variable_create(vcd_var_type_t type, int width,
                                   const char *identifier, const char *name);
void vcd_variable_destroy(vcd_variable_t *var);
vcd_var_type_t vcd_parse_var_type(const char *type_str);
const char* vcd_var_type_to_string(vcd_var_type_t type);

// 值变化操作函数
vcd_value_change_t* vcd_value_change_create(const char *identifier, const char *value);
void vcd_value_change_destroy(vcd_value_change_t *change);

// 时间段操作函数
vcd_time_segment_t* vcd_time_segment_create(uint64_t timestamp);
void vcd_time_segment_destroy(vcd_time_segment_t *segment);
int vcd_time_segment_add_change(vcd_time_segment_t *segment, vcd_value_change_t *change);

// VCD文件操作函数
vcd_file_t* vcd_file_create(void);
void vcd_file_destroy(vcd_file_t *vcd);
int vcd_file_add_time_segment(vcd_file_t *vcd, vcd_time_segment_t *segment);
int vcd_file_add_variable(vcd_file_t *vcd, vcd_variable_t *var);
vcd_variable_t* vcd_file_find_variable_by_id(vcd_file_t *vcd, const char *identifier);
vcd_variable_t* vcd_file_find_variable_by_name(vcd_file_t *vcd, const char *name);

// 解析器操作函数
vcd_parser_t* vcd_parser_create(const char *filename);
void vcd_parser_destroy(vcd_parser_t *parser);
int vcd_parse_file(vcd_parser_t *parser);
int vcd_parse_line(vcd_parser_t *parser, const char *line);

// 工具函数
uint64_t vcd_parse_timestamp(const char *timestamp_str);
int vcd_validate_identifier(const char *identifier);
int vcd_validate_value(const char *value, int width);
const char* vcd_get_error_string(int error_code);

// 输出和调试函数
void vcd_print_header(const vcd_header_t *header);
void vcd_print_scope_tree(const vcd_scope_t *scope, int indent);
void vcd_print_variables(const vcd_file_t *vcd);
void vcd_print_time_segment(const vcd_time_segment_t *segment);
void vcd_print_statistics(const vcd_file_t *vcd);

#endif // VCD_PARSE_H
