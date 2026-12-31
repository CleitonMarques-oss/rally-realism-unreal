using UnrealBuildTool;

// UE 5.9: propriedades antigas de RTTI/excecoes/unity foram removidas
// de ModuleRules -- nao usar. A classe DEVE se chamar como o modulo
// (RallyRealism), senao o UBT falha ao procurar o tipo do modulo.
public class RallyRealism : ModuleRules
{
	public RallyRealism(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// So o que o codigo realmente usa. Niagara/EnhancedInput/UMG/Slate
		// removidos: sem uso no codigo e arriscados no build Web.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore"
		});
	}
}
