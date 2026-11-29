function present(value: any): string {
    return value ? "present" : "empty";
}

export function run(): void {
    console.log(present(0));
    console.log(present(9));
    console.log(present(""));
    console.log(present("hi"));
}
