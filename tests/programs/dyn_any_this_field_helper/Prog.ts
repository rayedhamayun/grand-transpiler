class Formatter {
    open: string;
    close: string;

    constructor(open: string, close: string) {
        this.open = open;
        this.close = close;
    }

    wrap(s: string): string {
        return this.open + s + this.close;
    }
}

class Report {
    helper: any;
    lines = 0;

    constructor(helper: any) {
        this.helper = helper;
    }

    line(x: number): string {
        this.lines++;
        return this.helper.wrap("" + x) + " " + this.lines;
    }
}

export function run(): void {
    const r = new Report(new Formatter("[", "]"));
    console.log(r.line(4));
    console.log(r.line(5));
    r.helper = new Formatter("<", ">");
    console.log(r.line(6));
    console.log(r.helper.open + r.helper.wrap("x"));
}
