package main

import (
	"bytes"
	"fmt"
	"io"
	"os"
	"text/template"
	"flag"
	"encoding/json"
	"io/ioutil"
	"strings"
	"path/filepath"
)

const sTemplate = `{{range .}}
type {{.TypeName}} struct {
{{range .Fields}}
	{{ .Name}} {{.Type}} "json:{{.JsonName}}"
{{end}}
}
{{end}}`

type (
	Type struct {
		TypeName string
		Fields   []Field
	}

	Field struct {
		Name string
		Type string
		JsonName string
	}
)
var (
	typesMap = make(map[string]struct{})
	fileds   = []Field{}
	types    = []*Type{}
)


func tmpl(w io.Writer, text string, Types interface{}) {
	t := template.New("code")
	template.Must(t.Parse(text))
	if err := t.Execute(w, Types); err != nil {
		panic(err)
	}
}


func parseInterface(structName string, jsonValue map[string]interface{}) {
	for name, value := range jsonValue {
		if v, _ := value.(map[string]interface{}); v != nil {
			parseInterface(name, v)
			tmpName := fmt.Sprintf("%s-%s", structName, name)
			if tmpName[:1] == "-" {
				typesMap["Taget"] = struct{}{}
				tmpName = "Taget-" + name
			}
			typesMap[name] = struct{}{}
			fileds = append(fileds, Field{Name: tmpName, Type: "struct"})
		} else {
			typ := ""
			switch value.(type) {
			case string:
				typ = "string"
			case []interface{}:
				obj := value.([]interface{})
				switch obj[0].(type) {
				case string:
					typ = "[]string"
				case int, int8, uint8, uint32, int32, int64, uint64, float32, float64:
					typ = "[]int"
				case map[string]interface{}:
					a := obj[0].(map[string]interface{})
					typesMap[name] = struct{}{}
					parseInterface(name, a)
					typ = "[]struct"
					break
				}
			case int, int8, uint8, uint32, int32, int64, uint64, float32, float64:
				typ = "int"
			case []map[string]interface{}:
				obj := value.([]map[string]interface{})
				parseInterface(name, obj[0])
			}
			tmpName := fmt.Sprintf("%s-%s", structName, name)
			if tmpName[:1] == "-" {
				typesMap["Taget"] = struct{}{}
				tmpName = "Taget-" + name
			}
			fileds = append(fileds, Field{Name: tmpName, Type: typ})
		}
	}
}

func getTypes(tmpFields  []Field){
	for typeName, _ := range typesMap {
		t := &Type{}
		t.TypeName = strings.ToUpper(typeName[:1])+ typeName[1:]
		for _, a := range tmpFields {
			if strings.Contains(a.Name, typeName) {
				filedNames := strings.Split(a.Name, "-")
				if typeName == filedNames[1] {
					continue
				}
				filed := filedNames[1]
				filed = strings.ToUpper(filed[:1])+ filed[1:]
				switch a.Type {
				case "struct":
					jsonName := filed
					filed += "_"
					t.Fields = append(t.Fields, Field{Name: filed, Type: fmt.Sprint(" *", filed),JsonName:strings.ToLower(jsonName)})
				case "int":
					t.Fields = append(t.Fields, Field{Name: filed, Type: "int",JsonName:strings.ToLower(filed)})
				case "string":
					t.Fields = append(t.Fields, Field{Name: filed, Type: "string",JsonName:strings.ToLower(filed)})
				case "[]int":
					t.Fields = append(t.Fields, Field{Name: filed, Type: "[]int",JsonName:strings.ToLower(filed)})
				case "[]string":
					t.Fields = append(t.Fields, Field{Name: filed, Type: "[]string",JsonName:strings.ToLower(filed)})
				case "[]struct":
					jsonName := filed
					filed += "_"
					typ := filedNames[1]
					typ = strings.ToUpper(typ[:1])+ typ[1:]
					t.Fields = append(t.Fields, Field{Name: filed, Type: fmt.Sprint(" []*", typ),JsonName:strings.ToLower(jsonName)})
				}
			}
		}
		types = append(types, t)
	}
}

func main() {
	jsonFile := flag.String("json","","crate go code json file")
	flag.Parse()
	pwd,err := os.Getwd()
	if err != nil{
		fmt.Fprintln(os.Stderr,"get pwd fail message:",err.Error())
		os.Exit(-1)
	}
	jsonBuf,err := ioutil.ReadFile(filepath.Join(pwd,*jsonFile))
	if err != nil{
		fmt.Fprintln(os.Stderr,"open json file error message:",err.Error())
		os.Exit(-1)
	}
	result := make(map[string]interface{})
	if err := json.Unmarshal(jsonBuf, &result); err != nil {
		fmt.Println("unmarshal json fail Message:", err.Error())
		os.Exit(-1)
	}
	parseInterface("", result)

	//step 去除重复Key
	tmpFields := []Field{}
	tmpTypeMaps := make(map[string]struct{})
	for _, a := range fileds {
		if _, ok := tmpTypeMaps[a.Name]; !ok {
			tmpFields = append(tmpFields, a)
			tmpTypeMaps[a.Name] = struct{}{}
		}
	}
	getTypes(tmpFields)
	buf := bytes.NewBufferString("")
	tmpl(buf, sTemplate, types)
	fmt.Fprintln(os.Stdout,"Create Go Code By Json File:",*jsonFile)
	if err := ioutil.WriteFile("./jsoncode.go",buf.Bytes(),os.ModePerm);err != nil{
		fmt.Fprintln(os.Stderr,"write json code fail message:",err.Error())
	}
}
