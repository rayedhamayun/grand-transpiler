class Partner {
    name: string;
    other: any = null;

    constructor(name: string) {
        this.name = name;
    }

    pair(p: any): void {
        this.other = p;
        p.other = this;
    }

    describe(): string {
        return this.name + " & " + (this.other === null ? "nobody" : this.other.name);
    }
}

export function run(): void {
    const a = new Partner("ann");
    const b = new Partner("bob");
    console.log(a.describe());
    a.pair(b);
    console.log(a.describe());
    console.log(b.describe());
    console.log(a.other.other.other.name);
}
