public class Prog {
    public static void run() {
        Object s = "";
        for (int i = 1; i <= 4; i++) {
            s = (String) s + i;
            s = (String) s + (i < 4 ? "," : ";");
        }
        System.out.println(s);
        Object n = 2;
        s = (String) s + ((Integer) n * 3);
        s = (String) s + ("-" + n);
        System.out.println(s + " " + ((String) s).length());
    }
}
