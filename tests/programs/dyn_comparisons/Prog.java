public class Prog {
    static void show(String label, boolean value) {
        System.out.println(label + (value ? " yes" : " no"));
    }

    public static void run() {
        int a = 3;
        int b = 8;
        show("lt", a < b);
        show("le", a <= 3);
        show("gt", a > b);
        show("ge", b >= 8);
        show("eq", a == 3);
        show("ne", a != b);
    }
}
