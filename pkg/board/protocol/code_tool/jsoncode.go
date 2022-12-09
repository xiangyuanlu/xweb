
type Packets struct {

	Id int "json:id"

	Desc string "json:desc"

	Actions_  []*Actions "json:actions"

	Fields []string "json:fields"

}

type Actions struct {

	Name string "json:name"

	Params []string "json:params"

}

type Flows struct {

	Id string "json:id"

	Flow_control_  []*Flow_control "json:flow_control"

}

type Flow_control struct {

	Id int "json:id"

	Type int "json:type"

	Actions_  []*Actions "json:actions"

	Packet_id int "json:packet_id"

	Params string "json:params"

}

type Taget struct {

	Protocol string "json:protocol"

	Description string "json:description"

	Transfer []string "json:transfer"

	Params []string "json:params"

	Private string "json:private"

	Fields_  []*Fields "json:fields"

	Packets_  []*Packets "json:packets"

	Flows_  []*Flows "json:flows"

}

type Fields struct {

	Default string "json:default"

	Parse_function string "json:parse_function"

	Padding_mode int "json:padding_mode"

	Padding_value string "json:padding_value"

	Desc string "json:desc"

	Length int "json:length"

	Value_source int "json:value_source"

	Name string "json:name"

	Convert_function string "json:convert_function"

}
