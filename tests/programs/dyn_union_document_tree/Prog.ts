class Element {
    tag: string;
    first: any;
    second: any;

    constructor(tag: string, first: any, second: any) {
        this.tag = tag;
        this.first = first;
        this.second = second;
    }
}

function render(n: any): string {
    if (n === null) {
        return "";
    }
    if (typeof n === "string") {
        return n;
    }
    return "<" + n.tag + ">" + render(n.first) + render(n.second) + "</" + n.tag + ">";
}

function textLength(n: any): number {
    if (n === null) {
        return 0;
    }
    if (typeof n === "string") {
        return n.length;
    }
    return textLength(n.first) + textLength(n.second);
}

export function run(): void {
    const doc = new Element("p", "hi ", new Element("b", "there", null));
    console.log(render(doc));
    console.log(textLength(doc));
    doc.second.second = new Element("i", "!", "?");
    console.log(render(doc));
    console.log(textLength(doc.second));
}
