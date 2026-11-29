class Registry {
    static total: any = 0;
    static names: any = "";

    static add(name: any): void {
        Registry.total = Registry.total + 1;
        Registry.names = Registry.names + name + ";";
    }
}

export function run(): void {
    Registry.add("a");
    Registry.add("b");
    console.log(Registry.total);
    console.log(Registry.names);
}
