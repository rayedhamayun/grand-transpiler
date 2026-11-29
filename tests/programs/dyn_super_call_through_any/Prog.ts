class Base {
    describe(): string {
        return "base";
    }
}

class Derived extends Base {
    override describe(): string {
        return super.describe() + "+derived";
    }
}

export function run(): void {
    let v: any = new Base();
    console.log(v.describe());
    v = new Derived();
    console.log(v.describe());
}
