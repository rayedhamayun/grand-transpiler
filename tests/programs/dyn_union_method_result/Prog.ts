class Parser {
    parse(text: string): any {
        if (text == "one") {
            return 1;
        }
        if (text == "two") {
            return 2;
        }
        return text;
    }
}

export function run(): void {
    const p = new Parser();
    console.log(p.parse("one"));
    console.log(p.parse("two"));
    console.log(p.parse("many"));
}
