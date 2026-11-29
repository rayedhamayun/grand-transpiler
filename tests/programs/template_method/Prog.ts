abstract class Report {
    protected lines = 0;

    abstract title(): string;

    abstract row(i: number): string;

    rows(): number {
        return 3;
    }

    render(): string {
        let out = "== " + this.title() + " ==";
        for (let i = 1; i <= this.rows(); i++) {
            out = out + " | " + this.row(i);
            this.lines++;
        }
        return out + " (" + this.lines + " lines)";
    }
}

class Squares extends Report {
    title(): string {
        return "squares";
    }

    row(i: number): string {
        return i + "^2=" + i * i;
    }
}

class Countdown extends Report {
    private from: number;

    constructor(from: number) {
        super();
        this.from = from;
    }

    title(): string {
        return "countdown from " + this.from;
    }

    row(i: number): string {
        return "" + (this.from - i + 1);
    }

    rows(): number {
        return this.from;
    }
}

export function run(): void {
    const s = new Squares();
    console.log(s.render());
    console.log(s.render());
    console.log(new Countdown(5).render());
}
