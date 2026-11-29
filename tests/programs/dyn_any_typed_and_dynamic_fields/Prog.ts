class Entry {
    key: string;
    value: any;

    constructor(key: any, value: number) {
        this.key = key;
        this.value = value;
    }

    bump(by: any): void {
        this.value += by;
    }
}

export function run(): void {
    const k: any = "apples";
    const e = new Entry(k, 3);
    e.bump(4);
    console.log(e.key + "=" + e.value);
    const f = new Entry(e.key + "!", e.value * 2);
    f.bump(e.value);
    console.log(f.key + "=" + f.value + " " + f.key.length);
}
