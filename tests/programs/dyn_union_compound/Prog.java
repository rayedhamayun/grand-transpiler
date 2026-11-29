public class Prog {
    public static void run() {
        Object acc = 1;
        acc = (Integer) acc + 2;
        System.out.println(acc);
        acc = "v";
        acc = (String) acc + 3;
        System.out.println(acc);
    }
}
