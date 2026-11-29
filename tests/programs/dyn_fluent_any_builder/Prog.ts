class Sentence {
    text = "";
    words = 0;

    add(w: string): Sentence {
        this.text = this.text + (this.text === "" ? "" : " ") + w;
        this.words++;
        return this;
    }
}

function build(start: any): any {
    return start.add("hello").add("world");
}

export function run(): void {
    const s: any = new Sentence();
    const r = build(s);
    console.log(r.text);
    console.log(build(r).text);
    console.log(r.add("again").words);
}
