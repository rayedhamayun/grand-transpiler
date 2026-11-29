class Size {
    units: number;
    source: string;

    constructor(v: any) {
        if (typeof v === "number") {
            this.units = v;
            this.source = "number";
        } else {
            this.units = v.length;
            this.source = "text '" + v + "'";
        }
    }
}

export function run(): void {
    const a = new Size(7);
    const b = new Size("abcd");
    console.log(a.units + " from " + a.source);
    console.log(b.units + " from " + b.source);
    console.log(new Size(a.units + b.units).units);
}
